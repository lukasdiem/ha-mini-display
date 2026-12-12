#include "hamd/app_manager.hpp"

#include "hamd/i18n.hpp"
#include "hamd/theme.hpp"

namespace hamd {

// ---------------------------------------------------------------- focus rules

namespace focus {

int choose(std::span<const Priority> wants, int current, int defaultIndex) {
    const int n = static_cast<int>(wants.size());
    auto valid = [n](int i) { return i >= 0 && i < n; };

    if (valid(current) && wants[current] == Priority::Alert) {
        return current;
    }
    for (int i = 0; i < n; ++i) {
        if (wants[i] == Priority::Alert) {
            return i;
        }
    }
    if (valid(current) && wants[current] != Priority::None) {
        return current;
    }
    if (valid(defaultIndex) && wants[defaultIndex] != Priority::None) {
        return defaultIndex;
    }
    int best = kNone;
    for (int i = 0; i < n; ++i) {
        if (wants[i] != Priority::None && (best == kNone || wants[i] > wants[best])) {
            best = i;
        }
    }
    return best;
}

int step(std::span<const Priority> wants, int current, int dir) {
    const int n = static_cast<int>(wants.size());
    if (n == 0) {
        return kNone;
    }
    const int d = dir >= 0 ? 1 : -1;
    int i = current < 0 ? 0 : current;
    for (int tries = 0; tries < n; ++tries) {
        i = (i + d + n) % n;
        if (wants[i] != Priority::None) {
            return i;
        }
    }
    return current;
}

}  // namespace focus

// ---------------------------------------------------------------- AppManager

AppManager::AppManager(StateStore& state) : state_(state) {}

bool AppManager::add(App& app) {
    if (count_ >= kMaxApps || started_) {
        return false;
    }
    app.focusCheck_ = [](void* self) { static_cast<AppManager*>(self)->reevaluate(); };
    app.showApp_ = [](void* self, std::string_view appId) { static_cast<AppManager*>(self)->show(appId, true); };
    app.focusCheckCtx_ = this;
    slots_[count_++].app = &app;
    return true;
}

void AppManager::start() {
    if (started_) {
        return;
    }
    started_ = true;

    if (auto lang = i18n::fromValue(state_.get(StateKey::Language))) {
        i18n::setLanguage(*lang);
    }

    for (std::size_t i = 0; i < count_; ++i) {
        Slot& slot = slots_[i];
        slot.screen = lv_obj_create(nullptr);
        theme::styleScreen(slot.screen);
        slot.app->build(slot.screen);

        // Page dots on top of the app's widgets.
        slot.dots = lv_obj_create(slot.screen);
        lv_obj_remove_style_all(slot.dots);
        lv_obj_set_size(slot.dots, LV_PCT(100), 5);
        lv_obj_set_pos(slot.dots, 0, 304);
        lv_obj_set_flex_flow(slot.dots, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(slot.dots, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(slot.dots, 4, 0);
        lv_obj_remove_flag(slot.dots, LV_OBJ_FLAG_CLICKABLE);
        for (auto& dot : slot.dot) {
            dot = lv_obj_create(slot.dots);
            lv_obj_remove_style_all(dot);
            lv_obj_set_style_radius(dot, 3, 0);
            lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        }

        lv_obj_add_flag(slot.screen, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(slot.screen, onEvent, LV_EVENT_ALL, this);
    }

    state_.subscribe(onStateThunk, this);

    std::array<Priority, kMaxApps> wants{};
    collectWants(wants);
    const int first = focus::choose(std::span(wants.data(), count_), focus::kNone, defaultIndex());
    showIndex(first, 0, false);
}

void AppManager::setOnTap(Callback cb, void* ctx) {
    onTap_ = cb;
    onTapCtx_ = ctx;
}

void AppManager::setOnLongPress(Callback cb, void* ctx) {
    onLongPress_ = cb;
    onLongPressCtx_ = ctx;
}

App* AppManager::current() const {
    return current_ >= 0 ? slots_[static_cast<std::size_t>(current_)].app : nullptr;
}

lv_obj_t* AppManager::screenOf(std::size_t index) const {
    return index < count_ ? slots_[index].screen : nullptr;
}

void AppManager::swipe(int dir) {
    std::array<Priority, kMaxApps> wants{};
    collectWants(wants);
    if (current_ >= 0 && wants[static_cast<std::size_t>(current_)] == Priority::Alert) {
        return;  // an alert stays until it clears
    }
    const int next = focus::step(std::span(wants.data(), count_), current_, dir);
    if (next != current_) {
        showIndex(next, dir, true);
    }
}

bool AppManager::show(std::string_view id, bool animate) {
    for (std::size_t i = 0; i < count_; ++i) {
        if (slots_[i].app->id() == id) {
            showIndex(static_cast<int>(i), 1, animate);
            return true;
        }
    }
    return false;
}

void AppManager::onStateThunk(void* ctx, StateKey key) {
    static_cast<AppManager*>(ctx)->onState(key);
}

void AppManager::onState(StateKey key) {
    if (key == StateKey::Language) {
        if (auto lang = i18n::fromValue(state_.get(StateKey::Language))) {
            i18n::setLanguage(*lang);
            for (std::size_t i = 0; i < count_; ++i) {
                slots_[i].app->onLanguageChanged();
            }
        }
    }
    for (std::size_t i = 0; i < count_; ++i) {
        slots_[i].app->onState(key);
    }
    reevaluate();
}

void AppManager::reevaluate() {
    if (!started_) {
        return;
    }
    std::array<Priority, kMaxApps> wants{};
    collectWants(wants);
    const int next = focus::choose(std::span(wants.data(), count_), current_, defaultIndex());
    if (next != current_) {
        showIndex(next, 1, true);
    } else if (current_ >= 0) {
        updateDots(slots_[static_cast<std::size_t>(current_)], current_);
    }
}

void AppManager::onEvent(lv_event_t* e) {
    auto* self = static_cast<AppManager*>(lv_event_get_user_data(e));
    switch (lv_event_get_code(e)) {
        case LV_EVENT_PRESSED:
            self->longPressed_ = false;
            break;
        case LV_EVENT_LONG_PRESSED:
            self->longPressed_ = true;
            if (self->onLongPress_ != nullptr) {
                self->onLongPress_(self->onLongPressCtx_);
            }
            break;
        case LV_EVENT_SHORT_CLICKED:
            if (self->onTap_ != nullptr) {
                self->onTap_(self->onTapCtx_);
            }
            break;
        case LV_EVENT_GESTURE: {
            if (self->longPressed_) {
                break;
            }
            const lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
            if (dir == LV_DIR_LEFT) {
                self->swipe(+1);
            } else if (dir == LV_DIR_RIGHT) {
                self->swipe(-1);
            }
            break;
        }
        default:
            break;
    }
}

void AppManager::collectWants(std::array<Priority, kMaxApps>& wants) const {
    for (std::size_t i = 0; i < count_; ++i) {
        wants[i] = slots_[i].app->wantsFocus();
    }
}

int AppManager::defaultIndex() const {
    const int32_t value = state_.get(StateKey::DefaultApp);
    return value >= 0 && static_cast<std::size_t>(value) < count_ ? static_cast<int>(value) : 0;
}

void AppManager::showIndex(int index, int dir, bool animate) {
    if (index < 0 || static_cast<std::size_t>(index) >= count_) {
        return;
    }
    if (current_ >= 0 && current_ != index) {
        slots_[static_cast<std::size_t>(current_)].app->onHide();
    }
    Slot& slot = slots_[static_cast<std::size_t>(index)];
    const bool changed = current_ != index;
    current_ = index;
    updateDots(slot, index);
    if (changed) {
        slot.app->onShow();
    }
    if (animate && changed) {
        const auto anim = dir >= 0 ? LV_SCREEN_LOAD_ANIM_MOVE_LEFT : LV_SCREEN_LOAD_ANIM_MOVE_RIGHT;
        lv_screen_load_anim(slot.screen, anim, theme::kTransitionMs, 0, false);
    } else {
        lv_screen_load(slot.screen);
    }
}

void AppManager::updateDots(Slot& slot, int shownIndex) const {
    std::array<Priority, kMaxApps> wants{};
    collectWants(wants);

    std::size_t visible = 0;
    for (std::size_t i = 0; i < count_; ++i) {
        lv_obj_t* dot = slot.dot[i];
        if (wants[i] == Priority::None || !slots_[i].app->isPage()) {
            lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        ++visible;
        const bool active = static_cast<int>(i) == shownIndex;
        lv_obj_remove_flag(dot, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(dot, active ? 14 : 5, 5);
        lv_obj_set_style_bg_color(dot, theme::color(active ? theme::rgb::kAccent : theme::rgb::kDim), 0);
    }
    for (std::size_t i = count_; i < kMaxApps; ++i) {
        lv_obj_add_flag(slot.dot[i], LV_OBJ_FLAG_HIDDEN);
    }
    if (visible < 2 || !slot.app->isPage()) {
        lv_obj_add_flag(slot.dots, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(slot.dots, LV_OBJ_FLAG_HIDDEN);
    }
}

}  // namespace hamd
