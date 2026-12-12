#pragma once

#include <cstdint>

namespace hamd::apps {

// When to remind about open windows, without any UI. Home Assistant reports how
// many windows are open; once any has been open for the reminder time, the
// reminder is due. "Later" waits the same time again. Closing every window ends
// it. Times are millisecond ticks passed in by the caller.
class WindowWatch {
public:
    // Call whenever the count from HA changes.
    void update(int32_t openCount, uint32_t now);
    void later(uint32_t now);

    [[nodiscard]] int32_t open() const { return open_; }
    [[nodiscard]] bool due(uint32_t now, uint32_t remindMs) const;
    [[nodiscard]] uint32_t openMs(uint32_t now) const;
    // Time until due; 0 once due or with every window closed.
    [[nodiscard]] uint32_t msUntilDue(uint32_t now, uint32_t remindMs) const;

private:
    int32_t open_ = 0;
    uint32_t since_ = 0;       // first window opened
    uint32_t remindFrom_ = 0;  // since_, or the last "later"
};

}  // namespace hamd::apps
