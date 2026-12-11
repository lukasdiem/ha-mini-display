#include <doctest/doctest.h>

#include <vector>

#include "hamd/state_store.hpp"

using hamd::StateKey;
using hamd::StateStore;

namespace {
void record(void* ctx, StateKey key) {
    static_cast<std::vector<StateKey>*>(ctx)->push_back(key);
}
}  // namespace

TEST_CASE("defaults match the documented settings") {
    StateStore s;
    CHECK(s.get(StateKey::TimeValid) == 0);
    CHECK(s.get(StateKey::Brightness) == 70);
    CHECK(s.get(StateKey::WasherRemaining) == hamd::kIdle);
}

TEST_CASE("listeners hear about changes only from dispatch, once per key") {
    StateStore s;
    std::vector<StateKey> seen;
    REQUIRE(s.subscribe(record, &seen));

    s.set(StateKey::AlertActive, 1);
    s.set(StateKey::AlertActive, 1);  // unchanged second write
    s.set(StateKey::WasherRemaining, 42);
    CHECK(seen.empty());

    CHECK(s.dispatch() == 2);
    CHECK(seen == std::vector{StateKey::AlertActive, StateKey::WasherRemaining});
    CHECK(s.get(StateKey::WasherRemaining) == 42);

    seen.clear();
    CHECK(s.dispatch() == 0);
    CHECK(seen.empty());
}

TEST_CASE("writing the current value is not a change") {
    StateStore s;
    s.set(StateKey::Brightness, 70);
    CHECK(s.dispatch() == 0);
}

TEST_CASE("a change and its revert before dispatch still notifies") {
    StateStore s;
    std::vector<StateKey> seen;
    s.subscribe(record, &seen);
    s.set(StateKey::AlertActive, 1);
    s.set(StateKey::AlertActive, 0);
    CHECK(s.dispatch() == 1);
    CHECK(s.get(StateKey::AlertActive) == 0);
}

TEST_CASE("subscribe rejects null and overflow") {
    StateStore s;
    CHECK_FALSE(s.subscribe(nullptr, nullptr));
    std::vector<StateKey> seen;
    for (std::size_t i = 0; i < StateStore::kMaxListeners; ++i) {
        CHECK(s.subscribe(record, &seen));
    }
    CHECK_FALSE(s.subscribe(record, &seen));
}

TEST_CASE("out-of-range keys are ignored") {
    StateStore s;
    s.set(StateKey::Count, 5);
    CHECK(s.get(StateKey::Count) == 0);
    CHECK(s.dispatch() == 0);
}
