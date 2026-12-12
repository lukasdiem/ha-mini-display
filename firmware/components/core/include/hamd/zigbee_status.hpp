#pragma once

#include <cstdint>

namespace hamd {

// StateKey::ZigbeeStatus
enum class ZigbeeStatus : uint8_t {
    Starting,
    Pairing,  // searching for a network to join
    Joined,
};

}  // namespace hamd
