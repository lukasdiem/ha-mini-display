#include <doctest/doctest.h>

#include <array>
#include <string_view>

#include "alert/alert_app.hpp"
#include "common/time_text.hpp"
#include "hamd/alerts.hpp"
#include "hamd/app_manager.hpp"
#include "laundry/laundry_app.hpp"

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
