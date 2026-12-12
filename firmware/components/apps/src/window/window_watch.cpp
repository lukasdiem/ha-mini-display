#include "window/window_watch.hpp"

namespace hamd::apps {

void WindowWatch::update(int32_t openCount, uint32_t now) {
    const int32_t count = openCount > 0 ? openCount : 0;
    if (open_ == 0 && count > 0) {
        since_ = now;
        remindFrom_ = now;
    }
    open_ = count;
}

void WindowWatch::later(uint32_t now) {
    remindFrom_ = now;
}

bool WindowWatch::due(uint32_t now, uint32_t remindMs) const {
    return open_ > 0 && now - remindFrom_ >= remindMs;
}

uint32_t WindowWatch::openMs(uint32_t now) const {
    return open_ > 0 ? now - since_ : 0;
}

uint32_t WindowWatch::msUntilDue(uint32_t now, uint32_t remindMs) const {
    if (open_ == 0 || due(now, remindMs)) {
        return 0;
    }
    return remindMs - (now - remindFrom_);
}

}  // namespace hamd::apps
