#include <doctest/doctest.h>

#include <array>
#include <string_view>

#include "alert/alert_app.hpp"
#include "common/time_text.hpp"
#include "hamd/alerts.hpp"
#include "hamd/app_manager.hpp"
#include "laundry/laundry_app.hpp"
#include "timer/kitchen_timer.hpp"
#include "timer/timer_app.hpp"
#include "window/window_app.hpp"
#include "window/window_watch.hpp"

using namespace hamd;        // NOLINT(google-build-using-namespace)
using namespace hamd::apps;  // NOLINT(google-build-using-namespace)

namespace {

struct Display {
    Display() : disp(lv_display_create(172, 320)) {
        lv_display_set_buffers(disp, buf.data(), nullptr, sizeof buf, LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(disp, [](lv_display_t* d, const lv_area_t*, uint8_t*) { lv_display_flush_ready(d); });
    }
    ~Display() { lv_display_delete(disp); }
    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;
    Display(Display&&) = delete;
    Display& operator=(Display&&) = delete;

    lv_display_t* disp;
    std::array<uint8_t, std::size_t{172} * 20 * 2> buf{};
};

class IdleApp final : public App {
public:
    [[nodiscard]] std::string_view id() const override { return "clock"; }
    void build(lv_obj_t* /*screen*/) override {}
    [[nodiscard]] Priority wantsFocus() const override { return Priority::Idle; }
};

}  // namespace

TEST_CASE("time text: end times wrap at midnight, 12 and 24 hour") {
    const LocalTime t{.hour = 23, .minute = 50};
    const HourMinute end = addMinutes(t, 25);
    CHECK(end.hour == 0);
    CHECK(end.minute == 15);
    CHECK(addMinutes(t, 24 * 60).hour == 23);
    CHECK(std::string_view(clockText({21, 56}, true).data()) == "21:56");
    CHECK(std::string_view(clockText({21, 56}, false).data()) == "9:56 PM");
    CHECK(std::string_view(clockText({0, 5}, false).data()) == "12:05 AM");
    CHECK(std::string_view(clockText({12, 0}, false).data()) == "12:00 PM");
}

TEST_CASE("alert: takes over, hides as a banner, returns, and lets go when cleared") {
    Display display;
    StateStore state;
    AppManager mgr(state);
    IdleApp clock;
    AlertApp alert(state);
    REQUIRE(mgr.add(clock));
    REQUIRE(mgr.add(alert));
    mgr.start();
    REQUIRE(mgr.current() == &clock);

    state.set(StateKey::AlertKind, static_cast<int32_t>(AlertKind::Hood));
    state.set(StateKey::AlertActive, 1);
    state.dispatch();
    CHECK(mgr.current() == &alert);

    state.set(StateKey::AlertSnoozed, 1);  // "Hide for 5 min"
    state.dispatch();
    CHECK(mgr.current() == &clock);

    state.set(StateKey::AlertSnoozed, 0);  // snooze over
    state.dispatch();
    CHECK(mgr.current() == &alert);

    state.set(StateKey::AlertActive, 0);
    state.dispatch();
    CHECK(mgr.current() == &clock);
    state.dispatch();  // the app clears the snooze flag itself
    CHECK(state.get(StateKey::AlertSnoozed) == 0);
}

TEST_CASE("laundry: running, finished, cancelled") {
    Display display;
    StateStore state;
    AppManager mgr(state);
    IdleApp clock;
    LaundryApp laundry(state);
    REQUIRE(mgr.add(clock));
    REQUIRE(mgr.add(laundry));
    mgr.start();
    CHECK(laundry.wantsFocus() == Priority::None);

    state.set(StateKey::WasherRemaining, 42);
    state.dispatch();
    CHECK(laundry.wantsFocus() == Priority::Info);
    CHECK(mgr.current() == &clock);  // info never yanks the screen

    state.set(StateKey::WasherRemaining, 0);  // finished
    state.dispatch();
    state.set(StateKey::WasherRemaining, kIdle);  // and switched off
    state.dispatch();
    CHECK(laundry.wantsFocus() == Priority::Info);  // waits for "OK"

    // A new run replaces the finished one; stopping it early is not "done".
    state.set(StateKey::WasherRemaining, 90);
    state.dispatch();
    state.set(StateKey::WasherRemaining, kIdle);
    state.dispatch();
    CHECK(laundry.wantsFocus() == Priority::None);

    // Switching straight to off in the last minutes counts as finished.
    state.set(StateKey::DryerRemaining, 3);
    state.dispatch();
    state.set(StateKey::DryerRemaining, kIdle);
    state.dispatch();
    CHECK(laundry.wantsFocus() == Priority::Info);
}

TEST_CASE("time text: durations") {
    CHECK(std::string_view(durationText(0).data()) == "0:00");
    CHECK(std::string_view(durationText(245).data()) == "4:05");
    CHECK(std::string_view(durationText(5999).data()) == "99:59");
    CHECK(std::string_view(durationText(-3).data()) == "0:00");
}

TEST_CASE("kitchen timer: set, run, pause, ring, stop") {
    using Phase = KitchenTimer::Phase;
    KitchenTimer t;
    uint32_t now = 0xFFFFF000U;  // runs across the tick wrap

    t.start(now);  // nothing set: stays put
    CHECK(t.phase(now) == Phase::Setting);
    t.add(60, now);
    t.add(5 * 60, now);
    CHECK(t.secondsLeft(now) == 360);

    t.start(now);
    CHECK(t.phase(now) == Phase::Running);
    now += 60'500;
    CHECK(t.secondsLeft(now) == 300);  // rounds up: 299.5 s shows as 5:00
    CHECK(t.permilleLeft(now) == 831);

    t.pause(now);
    now += 10'000;
    CHECK(t.phase(now) == Phase::Paused);
    CHECK(t.secondsLeft(now) == 300);
    t.add(60, now);  // more time while paused
    CHECK(t.secondsLeft(now) == 360);
    t.resume(now);

    now += 360'000;
    CHECK(t.phase(now) == Phase::Ringing);
    CHECK(t.secondsLeft(now) == 0);
    now += 42'000;
    CHECK(t.ringingMs(now) == 42'500);  // ended 0.5 s before

    t.reset();  // "Stop" keeps the length for next time
    CHECK(t.phase(now) == Phase::Setting);
    CHECK(t.secondsLeft(now) == 360);
    t.clear();
    CHECK(t.secondsLeft(now) == 0);
}

TEST_CASE("kitchen timer: limits and ringing ends by itself") {
    using Phase = KitchenTimer::Phase;
    KitchenTimer t;
    t.start(10'000, 0);  // from HA, over the limit
    CHECK(t.secondsLeft(0) == KitchenTimer::kMaxSeconds);
    t.add(600, 1000);
    CHECK(t.secondsLeft(1000) == KitchenTimer::kMaxSeconds);

    t.start(5, 0);
    CHECK(t.phase(5000) == Phase::Ringing);
    CHECK(t.phase(5000 + KitchenTimer::kRingMs) == Phase::Setting);
    CHECK(t.secondsLeft(5000 + KitchenTimer::kRingMs) == 5);
}

TEST_CASE("window watch: due after the reminder time, later, closed") {
    constexpr uint32_t kTen = 10U * 60U * 1000U;
    WindowWatch w;
    CHECK_FALSE(w.due(0, kTen));

    w.update(1, 1000);
    CHECK_FALSE(w.due(1000 + kTen - 1, kTen));
    CHECK(w.msUntilDue(1000 + kTen - 1, kTen) == 1);
    w.update(2, 5000);  // a second window keeps the first one's time
    CHECK(w.due(1000 + kTen, kTen));
    CHECK(w.openMs(1000 + kTen) == kTen);

    w.later(1000 + kTen);
    CHECK_FALSE(w.due(1000 + kTen + 1, kTen));
    CHECK(w.due(1000 + (2 * kTen), kTen));

    w.update(0, 2000 + (2 * kTen));
    CHECK_FALSE(w.due(3 * kTen, kTen));
    CHECK(w.openMs(3 * kTen) == 0);
}

TEST_CASE("timer app: started from HA, rings over other apps, stopped from HA") {
    Display display;
    StateStore state;
    AppManager mgr(state);
    IdleApp clock;
    TimerApp timer(state);
    REQUIRE(mgr.add(clock));
    REQUIRE(mgr.add(timer));
    mgr.start();
    CHECK(timer.wantsFocus() == Priority::Idle);

    state.set(StateKey::TimerStart, 2);
    state.dispatch();
    CHECK(timer.wantsFocus() == Priority::Info);
    CHECK(mgr.current() == &clock);
    state.dispatch();
    CHECK(state.get(StateKey::TimerStart) == kIdle);  // taken

    lv_tick_inc(2500);
    lv_timer_handler();
    CHECK(timer.wantsFocus() == Priority::Alert);
    CHECK(mgr.current() == &timer);

    state.set(StateKey::TimerStart, 0);
    state.dispatch();
    CHECK(timer.wantsFocus() == Priority::Idle);
    CHECK(mgr.current() == &timer);  // stays on the page it was on
}

TEST_CASE("window app: shown on swipe, reminds after the set time, gone when closed") {
    Display display;
    StateStore state;
    AppManager mgr(state);
    IdleApp clock;
    WindowApp window(state);
    REQUIRE(mgr.add(clock));
    REQUIRE(mgr.add(window));
    mgr.start();
    CHECK(window.wantsFocus() == Priority::None);

    state.set(StateKey::WindowRemindMin, 1);
    state.set(StateKey::WindowsOpen, 2);
    state.dispatch();
    CHECK(window.wantsFocus() == Priority::Info);
    CHECK(mgr.current() == &clock);

    lv_tick_inc(61U * 1000U);
    lv_timer_handler();
    CHECK(window.wantsFocus() == Priority::Alert);
    CHECK(mgr.current() == &window);

    state.set(StateKey::WindowsOpen, 0);
    state.dispatch();
    CHECK(window.wantsFocus() == Priority::None);
    CHECK(mgr.current() == &clock);
}
