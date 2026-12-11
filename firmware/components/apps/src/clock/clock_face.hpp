#pragma once

#include "hamd/time_source.hpp"
#include "lvgl.h"

namespace hamd::apps {

struct ClockView {
    LocalTime time;
    bool valid = false;  // false until the time was synced
    bool hour24 = true;
    bool setupHint = false;  // no Wi-Fi saved yet: say how to set it up
};

// One clock design. Faces live under apps/src/clock/ (stack_face.cpp, ...).
class ClockFace {
public:
    ClockFace() = default;
    virtual ~ClockFace() = default;
    ClockFace(const ClockFace&) = delete;
    ClockFace& operator=(const ClockFace&) = delete;
    ClockFace(ClockFace&&) = delete;
    ClockFace& operator=(ClockFace&&) = delete;

    virtual void build(lv_obj_t* parent) = 0;        // parent is a full-screen container
    virtual void update(const ClockView& view) = 0;  // also called after a language change
};

}  // namespace hamd::apps
