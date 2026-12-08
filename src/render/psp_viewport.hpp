#pragma once
#include "simulation.hpp"

namespace psp_viewport {
constexpr int screenHeight = 272;
constexpr int scaleDivisor = platformer::roomHeight * platformer::unit;

constexpr int screenPixels(int subpixels) {
    return subpixels * screenHeight / scaleDivisor;
}

constexpr int roomScreenWidth = screenPixels(platformer::roomWidth * platformer::unit);
constexpr int screenLeft = (480 - roomScreenWidth) / 2;

// Choose the room before applying the original sprite's visual offset. The
// scene, VRAM residency and local sprite origin must agree at room seams.
struct ScenePose {
    platformer::Player player;
    int room;

    ScenePose(const platformer::Player& simulated, bool originalOffset = false)
        : player(simulated), room(platformer::roomOf(simulated)) {
        if (originalOffset) {
            player.x += platformer::unit;
            player.y += 2 * platformer::unit;
        }
    }
};

struct Scissor {
    int x, y, width, height;
};

// Clipping uses exclusive right/bottom coordinates, whereas sceGuScissor
// accepts a size and derives its own inclusive endpoints.
constexpr Scissor scissorFromBounds(int left, int top, int right, int bottom) {
    return {left, top, right - left, bottom - top};
}

} // namespace psp_viewport
