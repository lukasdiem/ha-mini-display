#include "wifi/wifi_setup_app.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>

#include "hamd/i18n.hpp"
#include "hamd/theme.hpp"
#include "hamd/widgets.hpp"

namespace hamd::apps {

namespace {

constexpr uint32_t kTickMs = 1000;
constexpr int32_t kBackSize = 36;
constexpr int32_t kBackInset = 8;
constexpr int32_t kTitleX = kBackInset + kBackSize + 8;
constexpr int32_t kTitleY = 16;
constexpr int32_t kTitleRight = 10;
constexpr int32_t kQrBox = 104;
constexpr int32_t kQrSize = 92;
constexpr int32_t kQrY = 54;
constexpr int32_t kTextY = kQrY + kQrBox + 8;
constexpr int32_t kFooterBottom = -12;
constexpr int32_t kProgressY = 110;
constexpr uint32_t kQrDark = 0x000000;
constexpr uint32_t kQrLight = 0xFFFFFF;

lv_obj_t* column(lv_obj_t* parent, int32_t width, int32_t gap) {
    lv_obj_t* col = lv_obj_create(parent);
    lv_obj_remove_style_all(col);
    lv_obj_set_size(col, width, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(col, gap, 0);
    lv_obj_remove_flag(col, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(col, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(col, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return col;
}

// Full-screen, see-through container for one view.
lv_obj_t* layer(lv_obj_t* parent) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, LV_PCT(100), LV_PCT(100));
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return obj;
}

void setVisible(lv_obj_t* obj, bool visible) {
    if (visible) {
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

}  // namespace

void WifiSetupApp::build(lv_obj_t* screen) {
    const auto& f = theme::fonts();
    const int32_t textWidth = theme::kScreenWidth - (2 * theme::kSidePadding);

    buildBackButton(screen);
    title_ = ui::label(screen, {.font = f.title,
                                .color = theme::rgb::kText,
                                .width = theme::kScreenWidth - kTitleX - kTitleRight,
                                .align = LV_TEXT_ALIGN_LEFT});
    lv_obj_set_pos(title_, kTitleX, kTitleY);

    // ---- Hotspot open
    portal_ = layer(screen);

    lv_obj_t* qrBox = lv_obj_create(portal_);
    lv_obj_remove_style_all(qrBox);
    lv_obj_set_size(qrBox, kQrBox, kQrBox);
    lv_obj_set_style_bg_color(qrBox, theme::color(kQrLight), 0);
    lv_obj_set_style_bg_opa(qrBox, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(qrBox, 14, 0);
    lv_obj_align(qrBox, LV_ALIGN_TOP_MID, 0, kQrY);
    qr_ = lv_qrcode_create(qrBox);
    lv_qrcode_set_size(qr_, kQrSize);
    lv_qrcode_set_dark_color(qr_, theme::color(kQrDark));
    lv_qrcode_set_light_color(qr_, theme::color(kQrLight));
    lv_obj_center(qr_);

    lv_obj_t* text = column(portal_, textWidth, 2);
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, kTextY);
    scan_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = textWidth, .maxLines = 2});
    hotspot_ = ui::label(text, {.font = f.title, .color = theme::rgb::kAccent, .width = textWidth});
    password_ = ui::label(text, {.font = f.body, .color = theme::rgb::kText, .width = textWidth});
    then_ = ui::label(text, {.font = f.body, .color = theme::rgb::kMuted, .width = textWidth, .maxLines = 2});

    footer_ = ui::label(portal_, {.font = f.status, .color = theme::rgb::kMuted, .width = textWidth});
    lv_obj_align(footer_, LV_ALIGN_BOTTOM_MID, 0, kFooterBottom);

    // ---- Testing the network, or saved
    progress_ = column(screen, textWidth, 6);
    lv_obj_align(progress_, LV_ALIGN_TOP_MID, 0, kProgressY);
    headline_ = ui::label(progress_, {.font = f.title, .color = theme::rgb::kText, .width = textWidth});
    network_ = ui::label(progress_, {.font = f.emphasis, .color = theme::rgb::kAccent, .width = textWidth});
    lv_label_set_long_mode(network_, LV_LABEL_LONG_MODE_DOTS);  // any network name fits on one line
    lv_obj_set_height(network_, lv_font_get_line_height(f.emphasis));
    detail_ = ui::label(progress_, {.font = f.body, .color = theme::rgb::kMuted, .width = textWidth});

    refresh();
}

void WifiSetupApp::buildBackButton(lv_obj_t* screen) {
    lv_obj_t* back = lv_obj_create(screen);
    lv_obj_remove_style_all(back);
    lv_obj_set_size(back, kBackSize, kBackSize);
    lv_obj_set_pos(back, kBackInset, kBackInset);
    lv_obj_set_style_radius(back, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(back, theme::color(theme::rgb::kSurface), 0);
    lv_obj_set_style_bg_opa(back, LV_OPA_COVER, 0);
    lv_obj_set_ext_click_area(back, (theme::kTouchTarget - kBackSize) / 2);
    lv_obj_add_event_cb(back, onBack, LV_EVENT_CLICKED, this);

    // Chevron drawn as a line, so it needs no symbol font.
    static const std::array<lv_point_precise_t, 3> kChevron{{{20, 11}, {13, 18}, {20, 25}}};
    lv_obj_t* chevron = lv_line_create(back);
    lv_line_set_points(chevron, kChevron.data(), kChevron.size());
    lv_obj_set_style_line_width(chevron, 3, 0);
    lv_obj_set_style_line_rounded(chevron, true, 0);
    lv_obj_set_style_line_color(chevron, theme::color(theme::rgb::kText), 0);
    lv_obj_remove_flag(chevron, LV_OBJ_FLAG_CLICKABLE);
}

void WifiSetupApp::onShow() {
    refresh();
    if (timer_ == nullptr) {
        timer_ = lv_timer_create(onTick, kTickMs, this);
    }
}

void WifiSetupApp::onHide() {
    if (timer_ != nullptr) {
        lv_timer_delete(timer_);
        timer_ = nullptr;
    }
}

void WifiSetupApp::onState(StateKey key) {
    if (key == StateKey::WifiSetup) {
        refresh();
    }
}

Priority WifiSetupApp::wantsFocus() const {
    const auto setup = static_cast<WifiSetup>(state_.get(StateKey::WifiSetup));
    return setup == WifiSetup::Off ? Priority::None : Priority::Alert;
}

void WifiSetupApp::onTick(lv_timer_t* timer) {
    static_cast<WifiSetupApp*>(lv_timer_get_user_data(timer))->updateCountdown();
}

void WifiSetupApp::onBack(lv_event_t* e) {
    static_cast<WifiSetupApp*>(lv_event_get_user_data(e))->wifi_.closeSetup();
}

void WifiSetupApp::refresh() {
    using i18n::Str;
    info_ = wifi_.setupInfo();
    const auto setup = static_cast<WifiSetup>(state_.get(StateKey::WifiSetup));
    const bool waitingForPhone = setup == WifiSetup::Open || setup == WifiSetup::Failed || setup == WifiSetup::Off;

    lv_label_set_text_static(title_, i18n::tr(Str::wifi_title));
    setVisible(portal_, waitingForPhone);
    setVisible(progress_, !waitingForPhone);

    if (waitingForPhone) {
        if (std::strncmp(qrShown_.data(), info_.qr.data(), qrShown_.size()) != 0) {
            qrShown_ = info_.qr;
            lv_qrcode_update(qr_, qrShown_.data(), static_cast<uint32_t>(strnlen(qrShown_.data(), qrShown_.size())));
        }
        lv_label_set_text_static(scan_, i18n::tr(Str::wifi_scan));
        lv_label_set_text_static(hotspot_, info_.hotspot.data());
        i18n::format(passwordText_, i18n::tr(Str::wifi_password), {{"pw", info_.password.data()}});
        lv_label_set_text_static(password_, passwordText_.data());
        const bool failed = setup == WifiSetup::Failed;
        lv_label_set_text_static(then_, i18n::tr(failed ? Str::wifi_failed : Str::wifi_then));
        lv_obj_set_style_text_color(then_, theme::color(failed ? theme::rgb::kDanger : theme::rgb::kMuted), 0);
    } else {
        const bool joined = setup == WifiSetup::Joined;
        lv_label_set_text_static(headline_, i18n::tr(joined ? Str::wifi_connected : Str::wifi_connecting));
        lv_obj_set_style_text_color(headline_, theme::color(joined ? theme::rgb::kOk : theme::rgb::kText), 0);
        lv_label_set_text(network_, info_.joining.data());  // dots mode needs its own copy
        lv_label_set_text_static(detail_, joined ? i18n::tr(Str::wifi_saved) : "");
    }
    updateCountdown();
}

void WifiSetupApp::updateCountdown() {
    constexpr uint32_t kMaxShown = (99 * 60) + 59;
    const uint32_t left = std::min(wifi_.setupInfo().secondsLeft, kMaxShown);
    std::array<char, 16> t{};
    static_cast<void>(std::snprintf(t.data(), t.size(), "%u:%02u", static_cast<unsigned>(left / 60U),
                                    static_cast<unsigned>(left % 60U)));
    i18n::format(footerText_, i18n::tr(i18n::Str::wifi_closes_in), {{"t", t.data()}});
    lv_label_set_text_static(footer_, footerText_.data());
}

}  // namespace hamd::apps
