#pragma once

#include <array>
#include <cstdint>
#include "terrain.hpp"

namespace platformer {

constexpr int unit = 256; // Fixed-point units per world pixel.
constexpr int tilePixels = 8;
constexpr int roomColumns = 60;
constexpr int roomRows = 45;
constexpr int roomWidth = roomColumns * tilePixels;
constexpr int roomHeight = roomRows * tilePixels;
constexpr int roomCount = 3;
constexpr int bodyWidth = 16 * unit;
constexpr int bodyHeight = 24 * unit;
constexpr int maxCharge = 36;
// PC reference: launch magnitude = 17/70 * (min(held ticks,35)+1).
// Round once to the existing Q8 format; no changes to saved state or packs.
constexpr int referenceWalk = 384;
constexpr int referenceLaunchY(int held) {
    return ((1 + (held < 35 ? held : 35)) * 17 * unit + 35) / 70;
}

struct Platform {
    int room, x, y, width, height; // Room index from the top and coordinates in tiles.
};

inline constexpr std::array platforms{
    Platform{0, 14, 13, 15, 1},
    Platform{0, 25, 25, 15, 1},
    Platform{0, 43, 37, 15, 1},
    Platform{1, 30, 4, 14, 1},
    Platform{1, 14, 16, 14, 1},
    Platform{1,  0, 28, 13, 1},
    Platform{1, 14, 40, 13, 1},
    Platform{2, 28, 7, 13, 1},
    Platform{2, 38, 19, 15, 1},
    Platform{2, 22, 31, 14, 1},
    Platform{2,  0, 43, 60, 2},
};

struct Input {
    bool left = false;
    bool right = false;
    bool jump = false;
};

struct Player {
    int x = 80 * unit;
    int y = ((roomCount - 1) * roomHeight + 43 * tilePixels) * unit - bodyHeight;
    int vx = 0;
    int vy = 0;
    int charge = 0;
    int recovery = 0;
    bool grounded = true;
    bool jumpWasHeld=false, jumpAvailable=false; // transient edge/consume state
    bool knocked253=false;
    int verticalResidual253=0, positionResidual253=0;
    uint8_t iceResidual254=2, iceAccelResidual254=2;
    bool windLatch254=false;
    int lastWindRoom254=-1;
    uint8_t gravityRemainder253=0; // candidate-only rational accumulator
    uint8_t jumpDirectionHistory = 0; // transient; old save layout unchanged
};

struct Physics {
    std::int32_t walk = 512, gravity = 108, terminal = 3840;
    std::int32_t hardLanding = 3584, recovery = 12, chargeFrames = maxCharge;
    std::int32_t jumpX = 640, chargeX = 12, jumpY = 1024, chargeY = 56;
    std::int32_t rebound = 192; // Fraction in 1/256.
};
bool validPhysics(const Physics& physics);

struct World {
    const std::uint64_t* rows;
    int roomCount;
    Physics physics{};
    const std::uint64_t* slopeUpRight = nullptr;
    const std::uint64_t* slopeUpLeft = nullptr;
    bool controlProfile11 = false; // runtime-only; no pack format change
    const Terrain12* terrain12 = nullptr;
    uint32_t tick12 = 0;
    bool slopeFidelity022 = false; // experimental, not serialized
    bool parity253 = false; // isolated candidate, never implicit in gameplay
    bool bodyOnly253 = false; // differential body probes only
    int windOverride253 = 2147483647; // recorded force or sentinel
};

inline int width253(const World& w){return w.parity253?18*unit:bodyWidth;}
inline int height253(const World& w){return w.parity253?26*unit:bodyHeight;}
const World& demoWorld();
bool validSpawn(const World& world, int x, int y);
bool validBody(const World& world,const Player& player);
int roomOf(const Player& player);
void step(Player& player, Input input, const World& world = demoWorld());

} // namespace platformer
