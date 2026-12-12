#pragma once

#include <array>

#include "common/time_text.hpp"
#include "hamd/app.hpp"
#include "hamd/i18n.hpp"
#include "hamd/state_store.hpp"
#include "hamd/theme.hpp"

namespace hamd::apps {

// Washer and dryer: one card per running machine with minutes left, progress
// and end time. When a machine finishes, a "done" screen asks to confirm it was
// unloaded. Hidden while both machines are off and nothing is waiting.
class LaundryApp final : public App {
public:
    explicit LaundryApp(StateStore& state) : state_(state) {}
    ~LaundryApp() override { onHide(); }
    LaundryApp(const LaundryApp&) = delete;
    LaundryApp& operator=(const LaundryApp&) = delete;
    LaundryApp(LaundryApp&&) = delete;
    LaundryApp& operator=(LaundryApp&&) = delete;

    [[nodiscard]] std::string_view id() const override { return "laundry"; }
    void build(lv_obj_t* screen) override;
    void onShow() override;
    void onHide() override;
    void onState(StateKey key) override;
    void onLanguageChanged() override { refresh(); }
    [[nodiscard]] Priority wantsFocus() const override;

    // A finished machine stops asking for attention after this long.
    static constexpr uint32_t kDoneForgetMs = 2U * 60U * 60U * 1000U;
    // Going straight to "off" with this little left still counts as finished.
    static constexpr int32_t kFinishSlackMin = 5;

private:
    struct Machine {
        StateKey key = StateKey::WasherRemaining;
        i18n::Str name = i18n::Str::laundry_washer;
        i18n::Str doneTitle = i18n::Str::laundry_washer_done;
        uint32_t color = 0;
        bool dryer = false;

        int32_t remaining = kIdle;
        int32_t total = 0;  // longest remaining seen this run, for the progress bar
        bool done = false;
        uint32_t doneAtTick = 0;
        HourMinute finishedAt{};

        lv_obj_t* card = nullptr;
        lv_obj_t* label = nullptr;
        lv_obj_t* number = nullptr;
        lv_obj_t* unit = nullptr;
        lv_obj_t* bar = nullptr;
        lv_obj_t* ends = nullptr;
        std::array<char, 24> numberText{};
        std::array<char, 40> endsText{};
    };

    [[nodiscard]] static bool running(int32_t remaining) { return remaining != kIdle && remaining > 0; }
    static void onOk(lv_event_t* e);
    static void onTick(lv_timer_t* timer);

    static void buildCard(Machine& m, lv_obj_t* parent);
    void buildDone(lv_obj_t* screen);
    void update(Machine& m);
    [[nodiscard]] Machine* pendingDone();
    void refresh();
    static void refreshCard(Machine& m, const LocalTime& now, bool hour24, bool timeValid);

    StateStore& state_;
    std::array<Machine, 2> machines_{{
        {.key = StateKey::WasherRemaining,
         .name = i18n::Str::laundry_washer,
         .doneTitle = i18n::Str::laundry_washer_done,
         .color = theme::rgb::kWasher,
         .dryer = false},
        {.key = StateKey::DryerRemaining,
         .name = i18n::Str::laundry_dryer,
         .doneTitle = i18n::Str::laundry_dryer_done,
         .color = theme::rgb::kDryer,
         .dryer = true},
    }};
    lv_timer_t* timer_ = nullptr;

    lv_obj_t* clock_ = nullptr;
    lv_obj_t* cardsView_ = nullptr;
    lv_obj_t* title_ = nullptr;
    lv_obj_t* doneView_ = nullptr;
    lv_obj_t* doneTitle_ = nullptr;
    lv_obj_t* doneAt_ = nullptr;
    lv_obj_t* doneHint_ = nullptr;
    lv_obj_t* okLabel_ = nullptr;
    std::array<char, 24> clockText_{};
    std::array<char, 40> doneAtText_{};
};

}  // namespace hamd::apps
