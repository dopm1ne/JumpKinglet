#pragma once
#include <array>
#include <cstdint>
namespace platformer {
// Runtime sidecar. One 64-bit mask per row and material, all collision data resident.
struct Terrain12 {
    enum Material { Solid, FloorRise, FloorFall, RoofRise, RoofFall, Ice, Snow, ThinSnow, Sand, Wind, NoWind, Water, LowGravity, Count };
    static constexpr int maxRows=64*45;
    std::array<std::array<uint64_t,maxRows>,Count> rows{};
    std::array<bool,64> windRoom{};
};
}
