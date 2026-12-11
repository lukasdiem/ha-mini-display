#include "hamd/net/portal_codec.hpp"

#include <algorithm>
#include <cstdio>

namespace hamd::net {

namespace {

int hexDigit(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

// URL-decodes `in` into `out`. Returns the length or -1.
int urlDecode(std::string_view in, std::span<char> out) {
    if (out.empty()) {
        return -1;
    }
    std::size_t n = 0;
    for (std::size_t i = 0; i < in.size(); ++i) {
        char c = in[i];
        if (c == '+') {
            c = ' ';
        } else if (c == '%') {
            if (i + 2 >= in.size()) {
                return -1;
            }
            const int hi = hexDigit(in[i + 1]);
            const int lo = hexDigit(in[i + 2]);
            if (hi < 0 || lo < 0) {
                return -1;
            }
            c = static_cast<char>((hi << 4) | lo);
            i += 2;
        }
        if (n + 1 >= out.size()) {
            return -1;  // keep room for the NUL
        }
        out[n++] = c;
    }
    out[n] = '\0';
    return static_cast<int>(n);
}

}  // namespace

int formValue(std::string_view body, std::string_view key, std::span<char> out) {
    std::size_t pos = 0;
    while (pos <= body.size()) {
        std::size_t end = body.find('&', pos);
        if (end == std::string_view::npos) {
            end = body.size();
        }
        const std::string_view pair = body.substr(pos, end - pos);
        const std::size_t eq = pair.find('=');
        if (eq != std::string_view::npos && pair.substr(0, eq) == key) {
            return urlDecode(pair.substr(eq + 1), out);
        }
        pos = end + 1;
    }
    return -1;
}

bool validSsid(std::string_view ssid) {
    return !ssid.empty() && ssid.size() <= kMaxSsid && ssid.find('\0') == std::string_view::npos;
}

bool validPassphrase(std::string_view pass) {
    if (pass.empty()) {
        return true;
    }
    if (pass.size() == kMaxPassphrase) {
        return std::all_of(pass.begin(), pass.end(), [](char c) { return hexDigit(c) >= 0; });
    }
    return pass.size() >= 8 && pass.size() < kMaxPassphrase &&
           std::all_of(pass.begin(), pass.end(), [](char c) { return c >= 0x20 && c <= 0x7E; });
}

bool validTimeZone(std::string_view tz) {
    if (tz.size() < 3 || tz.size() > kMaxTimeZone) {
        return false;
    }
    return std::all_of(tz.begin(), tz.end(), [](char c) {
        const bool alnum = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        return alnum || std::string_view("+-,./:<>").find(c) != std::string_view::npos;
    });
}

TextBuffer::TextBuffer(std::span<char> buf) : buf_(buf) {
    if (buf_.empty()) {
        ok_ = false;
    } else {
        buf_[0] = '\0';
    }
}

void TextBuffer::put(char c) {
    if (!ok_ || len_ + 1 >= buf_.size()) {
        ok_ = false;
        return;
    }
    buf_[len_++] = c;
    buf_[len_] = '\0';
}

TextBuffer& TextBuffer::raw(std::string_view s) {
    for (const char c : s) {
        put(c);
    }
    return *this;
}

TextBuffer& TextBuffer::jsonString(std::string_view s) {
    put('"');
    for (const char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            put('\\');
            put(c);
        } else if (u < 0x20) {
            std::array<char, 7> esc{};
            static_cast<void>(std::snprintf(esc.data(), esc.size(), "\\u%04x", u));
            raw(esc.data());
        } else {
            put(c);
        }
    }
    put('"');
    return *this;
}

TextBuffer& TextBuffer::number(int32_t n) {
    std::array<char, 12> s{};
    static_cast<void>(std::snprintf(s.data(), s.size(), "%ld", static_cast<long>(n)));
    return raw(s.data());
}

bool wifiQrPayload(std::string_view ssid, std::string_view pass, TextBuffer& out) {
    const auto escaped = [&out](std::string_view s) {
        for (const char c : s) {
            if (std::string_view("\\;,:\"").find(c) != std::string_view::npos) {
                out.raw("\\");
            }
            out.raw({&c, 1});
        }
    };
    out.raw(pass.empty() ? "WIFI:T:nopass;S:" : "WIFI:T:WPA;S:");
    escaped(ssid);
    out.raw(";");
    if (!pass.empty()) {
        out.raw("P:");
        escaped(pass);
        out.raw(";");
    }
    out.raw(";");
    return out.ok();
}

std::array<char, 16> hotspotName(std::span<const uint8_t, 6> mac) {
    std::array<char, 16> name{};
    static_cast<void>(std::snprintf(name.data(), name.size(), "HA-Display-%02X%02X", mac[4], mac[5]));
    return name;
}

std::array<char, 10> hotspotPassword(std::span<const uint8_t, 8> random) {
    constexpr std::string_view kAlphabet = "abcdefghjkmnpqrstuvwxyz23456789";
    std::array<char, 10> pw{};
    std::size_t out = 0;
    for (std::size_t i = 0; i < random.size(); ++i) {
        if (i == 4) {
            pw[out++] = '-';
        }
        pw[out++] = kAlphabet[random[i] % kAlphabet.size()];
    }
    pw[out] = '\0';
    return pw;
}

}  // namespace hamd::net
