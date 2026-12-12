#pragma once

// The display's Zigbee interface towards Home Assistant: one manufacturer
// cluster whose attributes map 1:1 onto StateStore keys. This table is the
// single source of truth; the ZHA quirk in ha/ mirrors it.
//
// Pure C++ (no ESP-IDF), so the mapping and its range checks are unit tested.

#include <array>
#include <cstdint>
#include <optional>
#include <span>

#include "hamd/state_store.hpp"

namespace hamd::zigbee {

inline constexpr uint16_t kClusterId = 0xFC00;
inline constexpr uint8_t kEndpoint = 1;

// ZCL data types used by the cluster (ZCL spec 2.6.2).
enum class ZclType : uint8_t {
    Bool = 0x10,
    Uint8 = 0x20,
    Uint16 = 0x21,
    Enum8 = 0x30,
};

struct Attribute {
    uint16_t id;
    StateKey key;
    ZclType type;
    int32_t min;
    int32_t max;
    int32_t initial;
    bool persistent;  // a setting: kept across restarts by the Zigbee stack
};

// Values written by Home Assistant. Append only; never renumber.
inline constexpr std::array kAttributes{
    // Live data from automations
    Attribute{0x0000, StateKey::AlertActive, ZclType::Bool, 0, 1, 0, false},
    Attribute{0x0001, StateKey::AlertKind, ZclType::Enum8, 0, 1, 0, false},
    Attribute{0x0003, StateKey::AlertPower, ZclType::Uint16, 0, 0xFFFF, 0xFFFF, false},
    Attribute{0x0010, StateKey::WasherRemaining, ZclType::Uint16, 0, 0xFFFF, 0xFFFF, false},
    Attribute{0x0011, StateKey::DryerRemaining, ZclType::Uint16, 0, 0xFFFF, 0xFFFF, false},
    Attribute{0x0050, StateKey::TimerStart, ZclType::Uint16, 0, 5999, 0, false},  // seconds, 0 stops
    Attribute{0x0060, StateKey::WindowsOpen, ZclType::Uint8, 0, 255, 0, false},
    // Settings
    Attribute{0x0020, StateKey::ClockFace, ZclType::Enum8, 0, 0, 0, true},
    Attribute{0x0021, StateKey::Brightness, ZclType::Uint8, 5, 100, 70, true},
    Attribute{0x0023, StateKey::DefaultApp, ZclType::Enum8, 0, 5, 0, true},
    Attribute{0x002A, StateKey::Language, ZclType::Enum8, 0, 1, 0, true},
    Attribute{0x002B, StateKey::TimeFormat, ZclType::Enum8, 0, 1, 0, true},
    Attribute{0x0061, StateKey::WindowRemindMin, ZclType::Uint8, 1, 120, 10, true},
};

[[nodiscard]] const Attribute* find(uint16_t attrId);

// Size in bytes of a value of this type.
[[nodiscard]] std::size_t sizeOf(ZclType type);

// Reads a little-endian ZCL value of `type`. Empty if the bytes are too short,
// the type is not the attribute's, or the value is out of range.
[[nodiscard]] std::optional<int32_t> decode(const Attribute& attr, uint8_t zclType, std::span<const uint8_t> bytes);

}  // namespace hamd::zigbee
