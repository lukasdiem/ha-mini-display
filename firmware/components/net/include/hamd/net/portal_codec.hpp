#pragma once

// Text handling for the Wi-Fi setup portal: form parsing, input checks, JSON
// and the Wi-Fi QR code. Pure functions, no ESP-IDF, so they are unit tested
// on the host.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace hamd::net {

inline constexpr std::size_t kMaxSsid = 32;        // bytes, 802.11 limit
inline constexpr std::size_t kMaxPassphrase = 64;  // 63 characters or 64 hex digits
inline constexpr std::size_t kMaxTimeZone = 63;    // POSIX TZ string

// Finds `key` in an application/x-www-form-urlencoded body and URL-decodes its
// value into `out` (NUL-terminated). Returns the decoded length, or -1 if the key
// is missing, the encoding is broken, or the value does not fit.
int formValue(std::string_view body, std::string_view key, std::span<char> out);

// Network name: 1 to 32 bytes, no NUL.
bool validSsid(std::string_view ssid);
// Empty (open network), 8 to 63 printable ASCII characters, or 64 hex digits.
bool validPassphrase(std::string_view pass);
// POSIX TZ string such as "CET-1CEST,M3.5.0,M10.5.0/3" or "<+03>-3".
bool validTimeZone(std::string_view tz);

// Appends text to a fixed buffer; remembers if anything did not fit.
class TextBuffer {
public:
    explicit TextBuffer(std::span<char> buf);

    TextBuffer& raw(std::string_view s);
    TextBuffer& jsonString(std::string_view s);  // quoted and escaped
    TextBuffer& number(int32_t n);

    [[nodiscard]] bool ok() const { return ok_; }
    [[nodiscard]] std::string_view view() const { return {buf_.data(), len_}; }

private:
    void put(char c);

    std::span<char> buf_;
    std::size_t len_ = 0;
    bool ok_ = true;
};

// "WIFI:T:WPA;S:<ssid>;P:<pass>;;" as phone cameras expect it, with \ ; , : "
// escaped. Returns false if it does not fit.
bool wifiQrPayload(std::string_view ssid, std::string_view pass, TextBuffer& out);

// Setup hotspot name from the last two MAC bytes: "HA-Display-7F3A".
std::array<char, 16> hotspotName(std::span<const uint8_t, 6> mac);

// Hotspot password from 8 random bytes: "abcd-efgh", without look-alike
// characters (no i, l, o, 0, 1) so it is easy to type from the screen.
std::array<char, 10> hotspotPassword(std::span<const uint8_t, 8> random);

}  // namespace hamd::net
