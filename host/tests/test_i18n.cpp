#include <doctest/doctest.h>

#include <array>
#include <cstring>
#include <string_view>

#include "hamd/i18n.hpp"

namespace i18n = hamd::i18n;
using std::string_view;

namespace {
struct LangGuard {
    LangGuard() = default;
    ~LangGuard() { i18n::setLanguage(i18n::Lang::en); }
    LangGuard(const LangGuard&) = delete;
    LangGuard& operator=(const LangGuard&) = delete;
    LangGuard(LangGuard&&) = delete;
    LangGuard& operator=(LangGuard&&) = delete;
};
}  // namespace

TEST_CASE("English is the first language and the default") {
    CHECK(i18n::kLanguages[0].lang == i18n::Lang::en);
    CHECK(i18n::language() == i18n::Lang::en);
    CHECK(string_view(i18n::tr(i18n::Str::app_clock)) == "Clock");
}

TEST_CASE("language enum values are stable") {
    // Stored in NVS and written by Home Assistant: never renumber.
    CHECK(static_cast<int>(i18n::Lang::en) == 0);
    CHECK(static_cast<int>(i18n::Lang::de) == 1);
    CHECK(i18n::fromValue(1) == i18n::Lang::de);
    CHECK_FALSE(i18n::fromValue(99).has_value());
}

TEST_CASE("German strings, lists and plurals") {
    LangGuard guard;
    i18n::setLanguage(i18n::Lang::de);
    CHECK(string_view(i18n::tr(i18n::Str::app_clock)) == "Uhr");
    CHECK(string_view(i18n::tr(i18n::StrList::clock_weekday_short, 3)) == "Mi.");
    CHECK(string_view(i18n::tr(i18n::StrList::clock_month_short, 2)) == "März");
    CHECK(string_view(i18n::tr(i18n::StrList::clock_month_short, 12)).empty());  // out of range
    CHECK(string_view(i18n::trPlural(i18n::Plural::unit_minutes_left, 1)) == "Noch {n} Min.");
}

TEST_CASE("format fills placeholders") {
    std::array<char, 32> buf{};
    const auto n = i18n::format(buf, "{wd}, {d}. {mon}", {{"wd", "Mi."}, {"d", "9"}, {"mon", "Dez."}});
    CHECK(string_view(buf.data()) == "Mi., 9. Dez.");
    CHECK(n == std::strlen("Mi., 9. Dez."));
}

TEST_CASE("format leaves unknown placeholders and unmatched braces visible") {
    std::array<char, 32> buf{};
    i18n::format(buf, "{x} {n", {{"n", "1"}});
    CHECK(string_view(buf.data()) == "{x} {n");
}

TEST_CASE("format truncates without splitting a UTF-8 character") {
    std::array<char, 5> buf{};     // room for 4 bytes
    i18n::format(buf, "Mär", {});  // M a 0xC3 0xA4 r -> "Mä" is 3 bytes, fits
    CHECK(string_view(buf.data()) == "Mär");
    std::array<char, 3> small{};  // room for 2 bytes: "M" + half of "ä"
    i18n::format(small, "Mä", {});
    CHECK(string_view(small.data()) == "M");
}
