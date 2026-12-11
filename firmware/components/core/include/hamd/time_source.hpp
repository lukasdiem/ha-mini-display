#pragma once

#include <cstdint>

namespace hamd {

struct LocalTime {
    int year = 1970;  // e.g. 2026
    int month = 0;    // 0..11
    int day = 1;      // 1..31
    int weekday = 4;  // 0 = Sunday
    int hour = 0;     // 0..23
    int minute = 0;
    int second = 0;
};

// Where the UI reads the wall clock from. The device uses the system clock
// (set from the Zigbee Time cluster); the simulator and tests pin a fixed time.
namespace time_source {

using NowFn = LocalTime (*)();

void setNowFn(NowFn fn);  // nullptr restores the system clock
LocalTime now();

}  // namespace time_source
}  // namespace hamd
