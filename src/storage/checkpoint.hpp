#pragma once

#include "simulation.hpp"

namespace checkpoint {

// A resting position in world pixels.
struct Position {
    int x, y;
};

class Store {
public:
    explicit Store(const platformer::World& world);
    bool restore(platformer::Player& player) const;
    bool save(Position position);

private:
    const platformer::World& world;
    Position position{};
    std::uint32_t sequence = 0;
    int slot = -1;
    unsigned damaged = 0;
};

} // namespace checkpoint
