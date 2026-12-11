#include "hamd/net/dns_reply.hpp"

#include <algorithm>

namespace hamd::net {

namespace {

constexpr std::size_t kHeader = 12;
constexpr std::size_t kMaxName = 255;
constexpr uint16_t kTypeA = 1;
constexpr uint16_t kTypeAny = 255;
constexpr uint16_t kClassIn = 1;
constexpr uint32_t kTtl = 60;
// Answer: name pointer (2), type (2), class (2), TTL (4), length (2), IPv4 (4).
constexpr std::size_t kAnswer = 16;

uint16_t read16(std::span<const uint8_t> b, std::size_t at) {
    return static_cast<uint16_t>((b[at] << 8) | b[at + 1]);
}

void write16(std::span<uint8_t> b, std::size_t at, uint16_t v) {
    b[at] = static_cast<uint8_t>(v >> 8);
    b[at + 1] = static_cast<uint8_t>(v & 0xFF);
}

}  // namespace

std::size_t dnsReply(std::span<const uint8_t> query, std::span<uint8_t> out, std::array<uint8_t, 4> ip) {
    if (query.size() < kHeader) {
        return 0;
    }
    const uint16_t flags = read16(query, 2);
    const bool isResponse = (flags & 0x8000U) != 0;
    const unsigned opcode = (flags >> 11U) & 0xFU;
    if (isResponse || opcode != 0 || read16(query, 4) != 1 || read16(query, 6) != 0) {
        return 0;  // only standard queries with exactly one question
    }

    // Question name: plain labels only (no compression in a question).
    std::size_t at = kHeader;
    std::size_t nameLen = 0;
    for (;;) {
        if (at >= query.size()) {
            return 0;
        }
        const uint8_t len = query[at];
        if (len == 0) {
            ++at;
            break;
        }
        if (len > 63) {
            return 0;
        }
        nameLen += len + 1U;
        if (nameLen > kMaxName) {
            return 0;
        }
        at += len + 1U;
    }
    if (at + 4 > query.size()) {
        return 0;
    }
    const uint16_t qtype = read16(query, at);
    const uint16_t qclass = read16(query, at + 2);
    at += 4;  // end of the question

    const bool answer = qclass == kClassIn && (qtype == kTypeA || qtype == kTypeAny);
    const std::size_t total = at + (answer ? kAnswer : 0);
    if (total > out.size()) {
        return 0;
    }

    // Header and question are echoed; additional records (EDNS) are dropped.
    std::copy_n(query.begin(), at, out.begin());
    const auto recursionDesired = static_cast<uint16_t>(flags & 0x0100U);
    write16(out, 2, static_cast<uint16_t>(0x8000U | 0x0400U | recursionDesired));  // response, authoritative
    write16(out, 6, answer ? 1 : 0);                                               // answers
    write16(out, 8, 0);                                                            // authority
    write16(out, 10, 0);                                                           // additional
    if (answer) {
        write16(out, at, 0xC000U | kHeader);  // pointer to the question name
        write16(out, at + 2, kTypeA);
        write16(out, at + 4, kClassIn);
        write16(out, at + 6, static_cast<uint16_t>(kTtl >> 16U));
        write16(out, at + 8, static_cast<uint16_t>(kTtl & 0xFFFFU));
        write16(out, at + 10, 4);
        std::copy(ip.begin(), ip.end(), out.begin() + static_cast<std::ptrdiff_t>(at + 12));
    }
    return total;
}

}  // namespace hamd::net
