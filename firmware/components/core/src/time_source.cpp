#include "hamd/time_source.hpp"

#include <ctime>

namespace hamd::time_source {

namespace {

LocalTime systemNow() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_r(&t, &tm);
    return {tm.tm_year + 1900, tm.tm_mon, tm.tm_mday, tm.tm_wday, tm.tm_hour, tm.tm_min, tm.tm_sec};
}

NowFn g_now = systemNow;

}  // namespace

void setNowFn(NowFn fn) {
    g_now = fn != nullptr ? fn : systemNow;
}

LocalTime now() {
    return g_now();
}

}  // namespace hamd::time_source
