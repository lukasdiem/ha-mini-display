#pragma once

#include <array>
#include <cstdint>

#include "hamd/time_source.hpp"

namespace hamd::apps {

struct HourMinute {
    int hour = 0;
    int minute = 0;
};

// The wall-clock time `minutes` from `t`, wrapping at midnight.
HourMinute addMinutes(const LocalTime& t, int32_t minutes);

// "21:56", or "9:56 PM" with a 12-hour clock.
std::array<char, 24> clockText(HourMinute hm, bool hour24);

}  // namespace hamd::apps
