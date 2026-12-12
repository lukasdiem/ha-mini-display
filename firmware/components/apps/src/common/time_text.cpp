#include "common/time_text.hpp"

#include <cstdio>

namespace hamd::apps {

namespace {
constexpr int kMinutesPerDay = 24 * 60;
}

HourMinute addMinutes(const LocalTime& t, int32_t minutes) {
    const int32_t start = (t.hour * 60) + t.minute;
    int32_t total = (start + (minutes % kMinutesPerDay)) % kMinutesPerDay;
    if (total < 0) {
        total += kMinutesPerDay;
    }
    return {.hour = static_cast<int>(total / 60), .minute = static_cast<int>(total % 60)};
}

std::array<char, 24> clockText(HourMinute hm, bool hour24) {
    std::array<char, 24> out{};
    const int h = ((hm.hour % 24) + 24) % 24;
    const int m = ((hm.minute % 60) + 60) % 60;
    if (hour24) {
        static_cast<void>(std::snprintf(out.data(), out.size(), "%02d:%02d", h, m));
    } else {
        const int h12 = h % 12 == 0 ? 12 : h % 12;
        static_cast<void>(std::snprintf(out.data(), out.size(), "%d:%02d %s", h12, m, h < 12 ? "AM" : "PM"));
    }
    return out;
}

std::array<char, 16> durationText(int32_t seconds) {
    std::array<char, 16> out{};
    const int32_t s = seconds > 0 ? seconds : 0;
    static_cast<void>(
        std::snprintf(out.data(), out.size(), "%ld:%02ld", static_cast<long>(s / 60), static_cast<long>(s % 60)));
    return out;
}

}  // namespace hamd::apps
