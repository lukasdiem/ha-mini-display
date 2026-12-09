#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <string_view>

#include "i18n_strings.hpp"  // generated from i18n/*.yml

namespace hamd::i18n {

// Active language. Missing keys fall back to English.
void setLanguage(Lang lang);
Lang language();

// Maps a stored value (NVS, Zigbee attribute) to a language that exists in this build.
std::optional<Lang> fromValue(int32_t value);

const char* tr(Str key);
const char* tr(StrList key, std::size_t index);
const char* trPlural(Plural key, int32_t n);

struct Arg {
    std::string_view name;  // placeholder name without braces
    std::string_view value;
};

// Copies tpl into out, replacing {name} placeholders. Always NUL-terminates
// and truncates if out is too small. Returns the length written.
std::size_t format(std::span<char> out, std::string_view tpl, std::initializer_list<Arg> args);

}  // namespace hamd::i18n
