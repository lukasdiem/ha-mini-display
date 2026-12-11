#include "hamd/i18n.hpp"

#include <atomic>

namespace hamd::i18n {

namespace {

std::atomic<std::size_t> g_index{0};  // index into kLanguages / detail::kTables

const detail::Table& active() {
    return detail::kTables[g_index.load(std::memory_order_relaxed)];
}
const detail::Table& base() {
    return detail::kTables[0];
}  // en is always first

// Drops a UTF-8 sequence cut off at the end of buf[0..len).
std::size_t trimIncompleteUtf8(const char* buf, std::size_t len) {
    std::size_t start = len;
    while (start > 0 && (static_cast<unsigned char>(buf[start - 1]) & 0xC0U) == 0x80U) {
        --start;
    }
    if (start == 0) {
        return len;
    }
    const auto lead = static_cast<unsigned char>(buf[start - 1]);
    std::size_t need = 1;
    if ((lead & 0xE0U) == 0xC0U) {
        need = 2;
    } else if ((lead & 0xF0U) == 0xE0U) {
        need = 3;
    } else if ((lead & 0xF8U) == 0xF0U) {
        need = 4;
    }
    return (len - (start - 1)) < need ? start - 1 : len;
}

}  // namespace

void setLanguage(Lang lang) {
    for (std::size_t i = 0; i < kLanguages.size(); ++i) {
        if (kLanguages[i].lang == lang) {
            g_index.store(i, std::memory_order_relaxed);
            return;
        }
    }
}

Lang language() {
    return kLanguages[g_index.load(std::memory_order_relaxed)].lang;
}

std::optional<Lang> fromValue(int32_t value) {
    for (const auto& info : kLanguages) {
        if (static_cast<int32_t>(info.lang) == value) {
            return info.lang;
        }
    }
    return std::nullopt;
}

const char* tr(Str key) {
    const auto idx = static_cast<std::size_t>(key);
    if (idx >= static_cast<std::size_t>(Str::Count)) {
        return "";
    }
    const char* s = active().strs[idx];
    return s != nullptr ? s : base().strs[idx];
}

const char* tr(StrList key, std::size_t index) {
    const auto idx = static_cast<std::size_t>(key);
    if (idx >= static_cast<std::size_t>(StrList::Count)) {
        return "";
    }
    const detail::ListRef* list = &active().lists[idx];
    if (list->items == nullptr) {
        list = &base().lists[idx];
    }
    return index < list->size ? list->items[index] : "";
}

const char* trPlural(Plural key, int32_t n) {
    const auto idx = static_cast<std::size_t>(key);
    if (idx >= static_cast<std::size_t>(Plural::Count)) {
        return "";
    }
    const detail::Table* table = &active();
    if (table->plurals[idx].other == nullptr) {
        table = &base();
    }
    const detail::PluralRef& p = table->plurals[idx];
    return table->isOne(n) ? p.one : p.other;
}

std::size_t format(std::span<char> out, std::string_view tpl, std::initializer_list<Arg> args) {
    if (out.empty()) {
        return 0;
    }
    std::size_t len = 0;
    bool truncated = false;
    const std::size_t cap = out.size() - 1;
    auto put = [&](std::string_view s) {
        for (char c : s) {
            if (len >= cap) {
                truncated = true;
                return;
            }
            out[len++] = c;
        }
    };

    std::size_t i = 0;
    while (i < tpl.size()) {
        if (tpl[i] == '{') {
            const std::size_t close = tpl.find('}', i + 1);
            if (close != std::string_view::npos) {
                const std::string_view name = tpl.substr(i + 1, close - i - 1);
                bool replaced = false;
                for (const Arg& a : args) {
                    if (a.name == name) {
                        put(a.value);
                        replaced = true;
                        break;
                    }
                }
                if (!replaced) {
                    put(tpl.substr(i, close - i + 1));  // leave unknown placeholders visible
                }
                i = close + 1;
                continue;
            }
        }
        put(tpl.substr(i, 1));
        ++i;
    }
    if (truncated) {
        len = trimIncompleteUtf8(out.data(), len);
    }
    out[len] = '\0';
    return len;
}

}  // namespace hamd::i18n
