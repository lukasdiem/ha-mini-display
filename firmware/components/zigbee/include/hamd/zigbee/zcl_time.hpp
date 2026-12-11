#pragma once

#include <array>
#include <cstdint>
#include <ctime>

namespace hamd::zigbee {

// ZCL time attributes count seconds from 2000-01-01 00:00 UTC.
inline constexpr int64_t kZclEpochUnix = 946684800;
inline constexpr uint32_t kZclTimeInvalid = 0xFFFFFFFF;

[[nodiscard]] constexpr int64_t toUnix(uint32_t zclTime) {
    return kZclEpochUnix + zclTime;
}

// The coordinator's UTC offset from its Time and LocalTime attributes, rounded
// to 15 minutes (both are read in one response, but whole seconds may tick).
[[nodiscard]] int32_t utcOffsetSeconds(uint32_t time, uint32_t localTime);

// A fixed-offset POSIX TZ string for an offset east of UTC: +3600 -> "<+01>-1",
// -16200 -> "<-0430>4:30". Used when no time zone was picked during Wi-Fi setup.
[[nodiscard]] std::array<char, 24> posixTimeZone(int32_t offsetSeconds);

}  // namespace hamd::zigbee
