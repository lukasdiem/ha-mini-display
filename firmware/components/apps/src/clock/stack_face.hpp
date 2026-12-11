#pragma once

#include "clock/clock_face.hpp"

namespace hamd::apps {

// "Stack": hours over minutes in big digits, date below. The default face.
class StackFace final : public ClockFace {
public:
    void build(lv_obj_t* parent) override;
    void update(const ClockView& view) override;

private:
    lv_obj_t* hours_ = nullptr;
    lv_obj_t* minutes_ = nullptr;
    lv_obj_t* date_ = nullptr;
    lv_obj_t* hint_ = nullptr;
    char hoursText_[4] = {};
    char minutesText_[4] = {};
    char dateText_[48] = {};
};

}  // namespace hamd::apps
