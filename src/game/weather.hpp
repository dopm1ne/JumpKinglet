#pragma once

#include <cstdint>

namespace weather20 {
constexpr uint32_t magic = 0x3032574a; // JW20
constexpr unsigned groups = 4, rooms = 43, maxRects = 192, maxSprites = 384;
constexpr int tile = 120;
struct Rect { uint16_t x0, y0, x1, y1; };
struct Room { uint16_t group, first, count, sprites; };
struct Effect { uint16_t fps, foreground; };
struct Data {
    uint16_t pixels[groups][256 * 256];
    uint32_t tag;
    uint16_t count, reserved;
    Effect effects[groups];
    Room screens[rooms];
    Rect rects[maxRects];
};
static_assert(sizeof(Data) == 526192);

constexpr unsigned countSprites(const Rect& r) {
    return unsigned(((r.x1-1)/tile - r.x0/tile + 1) * ((r.y1-1)/tile - r.y0/tile + 1));
}

inline bool valid(const Data& data) {
    if (data.tag != magic || data.reserved || data.count > maxRects) return false;
    for (const auto& e : data.effects)
        if (!e.fps || e.fps > 60 || e.foreground > 1) return false;
    for (unsigned i = 0; i < data.count; ++i) {
        const auto& r = data.rects[i];
        if (r.x0 >= r.x1 || r.y0 >= r.y1 || r.x1 > 480 || r.y1 > 360) return false;
    }
    for (const auto& r : data.screens) {
        if (!r.count) {
            if (r.first || r.group || r.sprites) return false;
            continue;
        }
        if (r.group >= groups || r.first + r.count > data.count || r.sprites > maxSprites) return false;
        unsigned total = 0;
        for (unsigned i = r.first; i < r.first + r.count; ++i) total += countSprites(data.rects[i]);
        if (total != r.sprites) return false;
    }
    return true;
}

constexpr unsigned frame(const Effect& effect, uint32_t tick) {
    return unsigned(uint64_t(tick) * effect.fps / 60 % 4);
}
}
