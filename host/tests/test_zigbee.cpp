#include <doctest/doctest.h>

#include <array>
#include <cstdint>
#include <set>
#include <string_view>

#include "hamd/zigbee/attributes.hpp"
#include "hamd/zigbee/zcl_time.hpp"

using namespace hamd;          // NOLINT(google-build-using-namespace)
using namespace hamd::zigbee;  // NOLINT(google-build-using-namespace)

TEST_CASE("zigbee attributes: ids and state keys are unique, defaults in range") {
    std::set<uint16_t> ids;
    std::set<StateKey> keys;
    for (const Attribute& a : kAttributes) {
        CHECK(ids.insert(a.id).second);
        CHECK(keys.insert(a.key).second);
        CHECK(a.initial >= a.min);
        CHECK(a.initial <= a.max);
        CHECK(find(a.id) == &a);
    }
    CHECK(find(0x7777) == nullptr);
}

TEST_CASE("zigbee attributes: values are decoded little-endian and range-checked") {
    const Attribute* washer = find(0x0010);
    REQUIRE(washer != nullptr);
    const std::array<uint8_t, 2> fortyTwo{42, 0};
    CHECK(decode(*washer, 0x21, fortyTwo) == 42);
    const std::array<uint8_t, 2> idle{0xFF, 0xFF};
    CHECK(decode(*washer, 0x21, idle) == kIdle);
    CHECK_FALSE(decode(*washer, 0x20, fortyTwo).has_value());                      // wrong type
    CHECK_FALSE(decode(*washer, 0x21, std::span(fortyTwo).first(1)).has_value());  // too short

    const Attribute* brightness = find(0x0021);
    REQUIRE(brightness != nullptr);
    const std::array<uint8_t, 1> full{100};
    const std::array<uint8_t, 1> tooBright{101};
    const std::array<uint8_t, 1> dark{0};
    CHECK(decode(*brightness, 0x20, full) == 100);
    CHECK_FALSE(decode(*brightness, 0x20, tooBright).has_value());
    CHECK_FALSE(decode(*brightness, 0x20, dark).has_value());  // never fully black

    const Attribute* active = find(0x0000);
    REQUIRE(active != nullptr);
    const std::array<uint8_t, 1> on{1};
    const std::array<uint8_t, 1> two{2};
    CHECK(decode(*active, 0x10, on) == 1);
    CHECK_FALSE(decode(*active, 0x10, two).has_value());
}

TEST_CASE("zigbee time: epoch, offsets and POSIX time zones") {
    CHECK(toUnix(0) == 946684800);
    CHECK(toUnix(850000000) == 946684800 + 850000000);

    CHECK(utcOffsetSeconds(1000000, 1000000 + 3600) == 3600);
    CHECK(utcOffsetSeconds(1000000, 1000000 + 7201) == 7200);     // a second ticked between reads
    CHECK(utcOffsetSeconds(1000000, 1000000 - 16199) == -16200);  // UTC-4:30
    CHECK(utcOffsetSeconds(1000000, 1000000 + 20700) == 20700);   // UTC+5:45
    CHECK(utcOffsetSeconds(1000000, 1000000 + 90000) == 0);       // nonsense

    CHECK(std::string_view(posixTimeZone(3600).data()) == "<+01>-1");
    CHECK(std::string_view(posixTimeZone(0).data()) == "<+00>0");
    CHECK(std::string_view(posixTimeZone(-18000).data()) == "<-05>5");
    CHECK(std::string_view(posixTimeZone(19800).data()) == "<+0530>-5:30");
    CHECK(std::string_view(posixTimeZone(-16200).data()) == "<-0430>4:30");
}
