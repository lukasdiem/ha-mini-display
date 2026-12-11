#include "hamd/zigbee/zcl_time.hpp"

#include <cstdio>
#include <cstdlib>

namespace hamd::zigbee {

namespace {
constexpr int32_t kQuarterHour = 15 * 60;
constexpr int32_t kMaxOffset = 14 * 3600;  // UTC+14 is the furthest zone
}  // namespace

int32_t utcOffsetSeconds(uint32_t time, uint32_t localTime) {
    const int64_t diff = static_cast<int64_t>(localTime) - static_cast<int64_t>(time);
    if (diff > kMaxOffset || diff < -kMaxOffset) {
        return 0;
    }
    const auto d = static_cast<int32_t>(diff);
    const int32_t half = d >= 0 ? kQuarterHour / 2 : -kQuarterHour / 2;
    return ((d + half) / kQuarterHour) * kQuarterHour;
}

std::array<char, 24> posixTimeZone(int32_t offsetSeconds) {
    std::array<char, 24> tz{};
    const bool east = offsetSeconds >= 0;
    const int32_t a = std::abs(offsetSeconds);
    const int32_t h = a / 3600;
    const int32_t m = (a % 3600) / 60;
    // POSIX counts the other way round: UTC+1 is "-1".
    if (m == 0) {
        static_cast<void>(std::snprintf(tz.data(), tz.size(), "<%c%02d>%s%d", east ? '+' : '-', static_cast<int>(h),
                                        east && a != 0 ? "-" : "", static_cast<int>(h)));
    } else {
        static_cast<void>(std::snprintf(tz.data(), tz.size(), "<%c%02d%02d>%s%d:%02d", east ? '+' : '-',
                                        static_cast<int>(h), static_cast<int>(m), east ? "-" : "", static_cast<int>(h),
                                        static_cast<int>(m)));
    }
    return tz;
}

}  // namespace hamd::zigbee
