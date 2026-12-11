#include <doctest/doctest.h>

#include "hamd/app_manager.hpp"

using namespace hamd;  // NOLINT(google-build-using-namespace)

namespace {

class FakeApp final : public App {
public:
    FakeApp(const char* id, Priority p) : id_(id), want_(p) {}
    [[nodiscard]] std::string_view id() const override { return id_; }
    void build(lv_obj_t* /*screen*/) override { ++built; }
    void onShow() override { ++shown; }
    void onHide() override { ++hidden; }
    void onState(StateKey /*key*/) override { ++states; }
    [[nodiscard]] Priority wantsFocus() const override { return want_; }
    void want(Priority p) { want_ = p; }

    int built = 0;
    int shown = 0;
    int hidden = 0;
    int states = 0;

private:
    const char* id_;
    Priority want_;
};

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

}  // namespace

TEST_CASE("app manager: start, alert takeover, return to default") {
    Display display;
    StateStore state;
    AppManager mgr(state);
    FakeApp clock("clock", Priority::Idle);
    FakeApp laundry("laundry", Priority::None);
    FakeApp alert("alert", Priority::None);
    REQUIRE(mgr.add(clock));
    REQUIRE(mgr.add(laundry));
    REQUIRE(mgr.add(alert));
    mgr.start();

    CHECK(clock.built == 1);
    CHECK(alert.built == 1);
    CHECK(mgr.current() == &clock);
    CHECK(clock.shown == 1);
    CHECK_FALSE(mgr.add(clock));  // no adding after start

    // Alert arrives through the state store.
    alert.want(Priority::Alert);
    state.set(StateKey::AlertActive, 1);
    state.dispatch();
    CHECK(mgr.current() == &alert);
    CHECK(clock.hidden == 1);
    CHECK(alert.states == 1);

    // Swiping away from an alert is not possible.
    mgr.swipe(+1);
    CHECK(mgr.current() == &alert);

    // Alert clears: back to the default app.
    alert.want(Priority::None);
    state.set(StateKey::AlertActive, 0);
    state.dispatch();
    CHECK(mgr.current() == &clock);

    // Laundry starts: stays on clock, but swipe reaches it.
    laundry.want(Priority::Info);
    state.set(StateKey::WasherRemaining, 42);
    state.dispatch();
    CHECK(mgr.current() == &clock);
    mgr.swipe(+1);
    CHECK(mgr.current() == &laundry);
    mgr.swipe(+1);
    CHECK(mgr.current() == &clock);  // alert skipped, wraps
}

TEST_CASE("app manager: show by id") {
    Display display;
    StateStore state;
    AppManager mgr(state);
    FakeApp a("a", Priority::Idle);
    FakeApp b("b", Priority::Idle);
    mgr.add(a);
    mgr.add(b);
    mgr.start();
    CHECK(mgr.show("b"));
    CHECK(mgr.current() == &b);
    CHECK_FALSE(mgr.show("missing"));
}
