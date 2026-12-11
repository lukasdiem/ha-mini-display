#pragma once

#include <string>
#include <vector>

#include "lvgl.h"

namespace hamd::sim {

// Checks every visible label on a screen:
//  - wrapped text stays within the label's line limit (ui::LabelSpec::maxLines)
//  - no single word is wider than its label (LVGL would break it mid-word)
//  - the label lies on the screen and outside the panel's rounded corners
// Returns one human-readable line per problem.
std::vector<std::string> checkTextFit(lv_obj_t* screen);

}  // namespace hamd::sim
