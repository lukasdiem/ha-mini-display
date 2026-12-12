#pragma once

#include <cstdint>

namespace hamd {

// StateKey::AlertKind. Values are sent by Home Assistant, so never renumber;
// append new kinds at the end.
enum class AlertKind : uint8_t {
    Generic = 0,  // any automation; generic wording
    Hood = 1,     // range hood running: do not light the fireplace
};

// Laundry minutes (StateKey::WasherRemaining / DryerRemaining):
//   kIdle (0xFFFF) = machine off, 0 = just finished, 1.. = minutes left.

}  // namespace hamd
