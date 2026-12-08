#pragma once

#include <array>
#include <cstdint>

namespace input_mapping {

// Indices match the PSP face-button order used by the runtime and save record.
constexpr unsigned kCross = 0;
constexpr unsigned kSquare = 1;
constexpr unsigned kTriangle = 2;
constexpr unsigned kCircle = 3;
constexpr unsigned kFaceCount = 4;

// Preserve non-face input bits. Combine aliases before jump edge detection.
inline unsigned mapButtons(unsigned raw, const unsigned (&buttons)[4],
                           const std::array<uint32_t, 4>& face, bool dualJump,
                           bool circleJump, bool replayChord, bool practice) {
    unsigned result = raw;
    for (auto button : buttons) {
        result &= ~button;
    }

    if (dualJump && circleJump) {
        // Practice reserves Circle for replay, even with this preset enabled.
        const unsigned jump = buttons[kCross] | (practice ? 0u : buttons[kCircle]);
        if (raw & jump) result |= buttons[kCross];
        if (raw & buttons[kSquare]) result |= buttons[kSquare];
        if (raw & buttons[kTriangle]) result |= buttons[kTriangle];
        if (practice && (raw & buttons[kCircle])) result |= buttons[kCircle];
    } else if (dualJump) {
        if (raw & (buttons[kCross] | buttons[kSquare])) result |= buttons[kCross];
        if (raw & buttons[kTriangle]) result |= buttons[kTriangle];
        if (raw & buttons[kCircle]) result |= buttons[replayChord ? kCircle : kSquare];
    } else {
        for (unsigned i = 0; i < kFaceCount; ++i) {
            if (face[i] < kFaceCount && (raw & buttons[face[i]])) {
                result |= buttons[i];
            }
        }
    }
    return result;
}

} // namespace input_mapping
