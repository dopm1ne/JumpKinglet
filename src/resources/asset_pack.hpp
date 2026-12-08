#pragma once

#include "simulation.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace assets {

constexpr int maxRooms = 64;
constexpr int atlasSize = 128;
constexpr int spriteSize = 32;
constexpr int wideAtlasSize = 256;
constexpr int maxSprites = 64;
constexpr int pageWidth = 512;
constexpr int pageTop = 256;
constexpr int pageBottom = 128;
constexpr int pagePixels = pageWidth * (pageTop + pageBottom);
constexpr int soundSamples = 4096;
constexpr int maxNpcs = 4;
constexpr int maxLines = 3;
constexpr int lineBytes = 28;

bool validText(const char* text, std::size_t capacity);

struct Npc {
    std::uint16_t x, y;
    std::uint8_t cell, lines;
    std::uint16_t reserved;
    char text[maxLines][lineBytes];
};

struct RoomInfo {
    std::uint32_t foreground;
    std::array<Npc, maxNpcs> npcs;
};

enum AnimationId { Idle, Walk, Charge, Rise, Fall, Recover, Touchdown, AnimationCount };
constexpr int maxAnimationFrames = 16;
enum SoundId { Jump, Land, Drop, SoundCount };

struct SpriteFrame {
    std::uint16_t u, v, width, height, pivotX, pivotY;
};

struct Scenery {
    std::uint16_t x, y, first, count, ticks;
};
constexpr int sceneryPerRoom = 4;

struct AnimationFrame {
    std::uint16_t cell, ticks;
};

struct Animation {
    std::uint16_t count, loop;
    std::array<AnimationFrame, maxAnimationFrames> frames;
};

struct Reader {
    void* context;
    bool (*read)(void*, std::uint32_t offset, void*, std::size_t);
    std::uint32_t size;
};

struct Pack {
    Reader reader{};
    platformer::World world{};
    platformer::Player spawn;
    char title[24]{};
    std::array<RoomInfo, maxRooms> roomInfo{};
    std::array<Animation, AnimationCount> animations{};
    alignas(64) std::array<std::int16_t, SoundCount * soundSamples> sounds;
    alignas(64) std::array<std::uint16_t, wideAtlasSize * wideAtlasSize * 2> atlas;
    unsigned int atlasWidth = atlasSize;
    bool richSprites = false;
    bool dropSound = false;
    std::size_t atlasBytes() const { return atlasWidth * atlasWidth * (richSprites ? 4 : 2); }
    std::array<SpriteFrame, maxSprites> sprites{};
    std::array<std::array<Scenery, sceneryPerRoom>, maxRooms> scenery;

    Pack() = default;
    Pack(const Pack&) = delete;
    Pack& operator=(const Pack&) = delete;
    bool load(Reader source);
    bool readRoom12(int room, std::uint16_t* bg, std::uint16_t* fg) const;
    bool readRoom12(Reader source,int room,std::uint16_t* bg,std::uint16_t* fg) const;

private:
    std::array<std::uint64_t, maxRooms * platformer::roomRows> rows;
    std::array<std::uint64_t, maxRooms * platformer::roomRows> slopeRight, slopeLeft;
    std::uint32_t pagesOffset = 0;
    std::array<std::uint32_t, maxRooms> foregroundOffsets;
    friend class RoomCache;
};

class RoomCache {
public:
    // The caller synchronizes the GE before reusing a slot and writes back new data.
    std::uint16_t* get(const Pack& pack, int room, bool& loaded);
    const std::uint16_t* foreground(const Pack& pack, int room, bool& loaded);
    void clear();
    void setForegroundBuffer(std::uint16_t* buffer);

private:
    struct Slot {
        alignas(64) std::array<std::uint16_t, pagePixels> pixels;
        int room = -1;
    };
    std::array<Slot, 2> slots;
    unsigned int next = 0;
    std::uint16_t* front = nullptr;
    int frontRoom = -1;
};

} // namespace assets
