#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace hamd::net {

// Answer for the setup hotspot's DNS server: every A question gets `ip`, so a
// phone that joins the hotspot opens the setup page (captive portal). Other
// record types get an empty answer. Returns the reply length, or 0 when the
// packet is not a well-formed single-question query and should be dropped.
std::size_t dnsReply(std::span<const uint8_t> query, std::span<uint8_t> out, std::array<uint8_t, 4> ip);

}  // namespace hamd::net
