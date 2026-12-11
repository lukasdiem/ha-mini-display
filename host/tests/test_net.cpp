#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include "doctest/doctest.h"
#include "hamd/net/dns_reply.hpp"
#include "hamd/net/portal_codec.hpp"

using namespace hamd::net;  // NOLINT(google-build-using-namespace)

namespace {

std::string field(std::string_view body, std::string_view key, std::size_t cap = 65) {
    std::vector<char> out(cap);
    const int n = formValue(body, key, out);
    return n < 0 ? std::string("<none>") : std::string(out.data(), static_cast<std::size_t>(n));
}

// A query for `name` with the given type, as a phone would send it.
std::vector<uint8_t> query(std::string_view name, uint16_t type, uint16_t id = 0x1234) {
    std::vector<uint8_t> q{
        static_cast<uint8_t>(id >> 8), static_cast<uint8_t>(id & 0xFF), 0x01, 0x00, 0, 1, 0, 0, 0, 0, 0, 0};
    std::size_t start = 0;
    while (start <= name.size()) {
        std::size_t dot = name.find('.', start);
        if (dot == std::string_view::npos) {
            dot = name.size();
        }
        q.push_back(static_cast<uint8_t>(dot - start));
        for (std::size_t i = start; i < dot; ++i) {
            q.push_back(static_cast<uint8_t>(name[i]));
        }
        start = dot + 1;
    }
    q.push_back(0);
    q.push_back(static_cast<uint8_t>(type >> 8));
    q.push_back(static_cast<uint8_t>(type & 0xFF));
    q.push_back(0);
    q.push_back(1);  // IN
    return q;
}

constexpr std::array<uint8_t, 4> kIp{192, 168, 4, 1};

}  // namespace

TEST_CASE("form values are found and URL-decoded") {
    const std::string_view body = "ssid=My+Home%21&pass=p%26ss%3Dword&tz=CET-1CEST%2CM3.5.0%2CM10.5.0%2F3";
    CHECK(field(body, "ssid") == "My Home!");
    CHECK(field(body, "pass") == "p&ss=word");
    CHECK(field(body, "tz") == "CET-1CEST,M3.5.0,M10.5.0/3");
    CHECK(field(body, "missing") == "<none>");
    CHECK(field("pass=", "pass") == "");
    CHECK(field("xssid=a&ssid=b", "ssid") == "b");  // whole key only
}

TEST_CASE("broken or oversized form values are rejected") {
    CHECK(field("ssid=abc%2", "ssid") == "<none>");
    CHECK(field("ssid=abc%", "ssid") == "<none>");
    CHECK(field("ssid=%zz", "ssid") == "<none>");
    CHECK(field("ssid=abcdef", "ssid", 6) == "<none>");  // needs 7 with the NUL
    CHECK(field("ssid=abcde", "ssid", 6) == "abcde");
    CHECK(field("ssid=a", "ssid", 0) == "<none>");
}

TEST_CASE("network names and passwords follow the 802.11 limits") {
    CHECK(validSsid("Home"));
    CHECK(validSsid(std::string(32, 'x')));
    CHECK_FALSE(validSsid(""));
    CHECK_FALSE(validSsid(std::string(33, 'x')));
    CHECK_FALSE(validSsid(std::string_view("a\0b", 3)));

    CHECK(validPassphrase(""));  // open network
    CHECK(validPassphrase("12345678"));
    CHECK(validPassphrase(std::string(63, 'p')));
    CHECK(validPassphrase(std::string(64, 'a')));  // raw hex key
    CHECK_FALSE(validPassphrase("1234567"));
    CHECK_FALSE(validPassphrase(std::string(64, 'p')));  // 64 but not hex
    CHECK_FALSE(validPassphrase(std::string(65, 'a')));
    CHECK_FALSE(validPassphrase("tab\there!"));
}

TEST_CASE("time zones are POSIX TZ strings and nothing else") {
    CHECK(validTimeZone("CET-1CEST,M3.5.0,M10.5.0/3"));
    CHECK(validTimeZone("<+03>-3"));
    CHECK(validTimeZone("IST-5:30"));
    CHECK(validTimeZone("UTC0"));
    CHECK_FALSE(validTimeZone("UT"));
    CHECK_FALSE(validTimeZone("CET;rm"));
    CHECK_FALSE(validTimeZone("CET 1"));
    CHECK_FALSE(validTimeZone(std::string(64, 'A')));
}

TEST_CASE("JSON strings are escaped") {
    std::array<char, 64> buf{};
    TextBuffer out(buf);
    out.raw("{").jsonString("a\"b\\c\n\x01").raw(",").number(-67).raw("}");
    CHECK(out.ok());
    CHECK(out.view() == R"({"a\"b\\c\u000a\u0001",-67})");
}

TEST_CASE("TextBuffer reports overflow and stays terminated") {
    std::array<char, 5> buf{};
    TextBuffer out(buf);
    out.raw("abcdef");
    CHECK_FALSE(out.ok());
    CHECK(out.view() == "abcd");
    CHECK(buf[4] == '\0');
}

TEST_CASE("Wi-Fi QR code text escapes special characters") {
    std::array<char, 96> buf{};
    TextBuffer out(buf);
    CHECK(wifiQrPayload("HA-Display-7F3A", "abcd-efgh", out));
    CHECK(out.view() == "WIFI:T:WPA;S:HA-Display-7F3A;P:abcd-efgh;;");

    std::array<char, 96> buf2{};
    TextBuffer esc(buf2);
    CHECK(wifiQrPayload(R"(a;b,c:d"e\f)", "", esc));
    CHECK(esc.view() == R"(WIFI:T:nopass;S:a\;b\,c\:d\"e\\f;;)");
}

TEST_CASE("hotspot name and password") {
    const std::array<uint8_t, 6> mac{0x40, 0x4C, 0xCA, 0x01, 0x7F, 0x3A};
    CHECK(std::string_view(hotspotName(mac).data()) == "HA-Display-7F3A");

    const std::array<uint8_t, 8> zeros{};
    CHECK(std::string_view(hotspotPassword(zeros).data()) == "aaaa-aaaa");
    const std::array<uint8_t, 8> ff{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    const auto generated = hotspotPassword(ff);
    const std::string_view pw(generated.data());
    CHECK(pw.size() == 9);
    CHECK(validPassphrase(pw));
    CHECK(pw.find_first_of("ilo01") == std::string_view::npos);
}

TEST_CASE("DNS: A questions are answered with the hotspot address") {
    const auto q = query("connectivitycheck.gstatic.com", 1);
    std::array<uint8_t, 512> out{};
    const std::size_t n = dnsReply(q, out, kIp);
    REQUIRE(n == q.size() + 16);
    CHECK(out[0] == 0x12);  // same id
    CHECK(out[1] == 0x34);
    CHECK((out[2] & 0x80) != 0);  // response
    CHECK((out[2] & 0x01) != 0);  // recursion desired echoed
    CHECK(out[7] == 1);           // one answer
    const std::size_t a = q.size();
    CHECK(out[a] == 0xC0);
    CHECK(out[a + 1] == 12);  // points at the question name
    CHECK(out[a + 3] == 1);   // type A
    CHECK(out[a + 11] == 4);  // address length
    CHECK(out[a + 12] == 192);
    CHECK(out[a + 15] == 1);
}

TEST_CASE("DNS: other record types get an empty answer") {
    const auto q = query("captive.apple.com", 28);  // AAAA
    std::array<uint8_t, 512> out{};
    CHECK(dnsReply(q, out, kIp) == q.size());
    CHECK(out[7] == 0);
}

TEST_CASE("DNS: malformed packets are dropped") {
    std::array<uint8_t, 512> out{};
    auto q = query("a.b", 1);

    CHECK(dnsReply(std::span(q).first(11), out, kIp) == 0);            // short header
    CHECK(dnsReply(std::span(q).first(q.size() - 1), out, kIp) == 0);  // cut question

    auto response = q;
    response[2] |= 0x80;
    CHECK(dnsReply(response, out, kIp) == 0);

    auto two = q;
    two[5] = 2;  // two questions
    CHECK(dnsReply(two, out, kIp) == 0);

    auto pointer = q;
    pointer[12] = 0xC0;  // compression in a question
    CHECK(dnsReply(pointer, out, kIp) == 0);

    std::array<uint8_t, 20> small{};
    CHECK(dnsReply(q, small, kIp) == 0);  // reply would not fit

    // Name longer than 255 bytes.
    std::string longName;
    for (int i = 0; i < 5; ++i) {
        longName += std::string(60, 'x') + ".";
    }
    longName += "com";
    CHECK(dnsReply(query(longName, 1), out, kIp) == 0);
}

TEST_CASE("DNS: random input never reads or writes out of bounds") {
    // Runs under AddressSanitizer in CI.
    std::mt19937 rng(42);  // NOLINT(cert-msc32-c,cert-msc51-cpp): fixed seed keeps the test repeatable
    std::uniform_int_distribution<int> byte(0, 255);
    std::uniform_int_distribution<std::size_t> len(0, 300);
    std::array<uint8_t, 512> out{};
    for (int i = 0; i < 20000; ++i) {
        std::vector<uint8_t> q(len(rng));
        for (auto& b : q) {
            b = static_cast<uint8_t>(byte(rng));
        }
        if (q.size() >= 6 && i % 2 == 0) {
            q[2] = 0x01;  // looks like a query, so parsing gets further
            q[3] = 0;
            q[4] = 0;
            q[5] = 1;
        }
        if (q.size() >= 8 && i % 2 == 0) {
            q[6] = 0;
            q[7] = 0;
        }
        const std::size_t n = dnsReply(q, out, kIp);
        CHECK(n <= out.size());
    }
}
