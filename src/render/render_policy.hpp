#pragma once
#include <cstdint>

namespace render_policy {

// Physical A/B evidence for Main Babe's 43-screen data set only.
constexpr unsigned modeForScreen(int screen) {
    if (screen < 1 || screen > 43)
        return 0;
    return screen == 4 || screen == 5 || screen == 14 || screen == 42
        ? 447u : 511u;
}

// Prefer the upward neighbor even while charging or settling on a platform.
// Near the bottom or within a conservative 30-tick descent horizon, prioritize
// the lower neighbor. This is only a streaming hint, never a physics change.
constexpr int streamDirection(int vy,int localY,int height){
    return vy>0&&height>0&&(std::int64_t(localY)>=std::int64_t(height)*2/3||
        std::int64_t(vy)*30>=std::int64_t(height)-localY)?-1:1;
}

// Main-thread state. A failed sidecar must not trigger a new disk read on
// every frame. Retry after a room change or a power/residency refresh.
class Hybrid {
    int screen_ = -1;
    bool rejected_ = false;

public:
    unsigned select(int screen, bool compatible, bool gameplay, bool refresh) {
        if (screen_ != screen || refresh) {
            screen_ = screen;
            rejected_ = false;
        }
        return compatible && gameplay && !rejected_ ? modeForScreen(screen) : 0;
    }
    void reject() { rejected_ = true; }
};

} // namespace render_policy
