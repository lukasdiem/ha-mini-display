#include <doctest/doctest.h>

#include <array>

#include "hamd/app_manager.hpp"

using hamd::Priority;
namespace focus = hamd::focus;

TEST_CASE("an alert takes over") {
    std::array w{Priority::Idle, Priority::Info, Priority::Alert};
    CHECK(focus::choose(w, 0, 0) == 2);
}

TEST_CASE("the current alert keeps focus over a later one") {
    std::array w{Priority::Alert, Priority::Idle, Priority::Alert};
    CHECK(focus::choose(w, 2, 1) == 2);
}

TEST_CASE("new info does not yank the user away") {
    std::array w{Priority::Idle, Priority::Info};
    CHECK(focus::choose(w, 0, 0) == 0);
}

TEST_CASE("when the current app has nothing to show, go to the default app") {
    std::array w{Priority::Idle, Priority::None, Priority::Info};
    CHECK(focus::choose(w, 1, 0) == 0);
}

TEST_CASE("if the default app cannot show, pick the highest other") {
    std::array w{Priority::Idle, Priority::None, Priority::Info};
    CHECK(focus::choose(w, focus::kNone, 1) == 2);
}

TEST_CASE("nothing to show") {
    std::array w{Priority::None, Priority::None};
    CHECK(focus::choose(w, focus::kNone, 0) == focus::kNone);
}

TEST_CASE("swiping skips apps with nothing to show and wraps") {
    std::array w{Priority::Idle, Priority::None, Priority::Info};
    CHECK(focus::step(w, 0, +1) == 2);
    CHECK(focus::step(w, 2, +1) == 0);
    CHECK(focus::step(w, 0, -1) == 2);
}

TEST_CASE("swiping with a single app stays put") {
    std::array w{Priority::Idle, Priority::None};
    CHECK(focus::step(w, 0, +1) == 0);
}
