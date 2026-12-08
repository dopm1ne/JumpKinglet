#include "asset_pack.hpp"

#include <cstring>

namespace assets {
namespace {

struct Header {
    char magic[4];
    std::uint32_t rooms, spawnX, spawnY;
};
// The pack is serialized little-endian for PSP.
struct Extension {
    char title[24];
    platformer::Physics physics;
};
static_assert(sizeof(Header) == 16 && sizeof(Animation) == 68 && sizeof(Extension) == 68);
static_assert(sizeof(Npc) == 92 && sizeof(RoomInfo) == 372);
static_assert(sizeof(SpriteFrame) == 12 && sizeof(Scenery) == 10);

} // namespace

bool validText(const char* text, std::size_t capacity) {
    constexpr char symbols[] = " .,!?:-";
    for (std::size_t i = 0; i < capacity; ++i) {
        const char c = text[i];
        if (!c)
            return i != 0;
        if (!(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && !std::strchr(symbols, c))
            return false;
    }
    return false;
}

bool Pack::load(Reader source) {
    world = {};
    reader = {};
    Header header{};
    if (!source.read || source.size < sizeof(header) || !source.read(source.context, 0, &header, sizeof(header)))
        return false;
    richSprites = std::memcmp(header.magic, "JKP3", 4) == 0;
    atlasWidth = richSprites ? wideAtlasSize : atlasSize;
    const bool extended = richSprites || std::memcmp(header.magic, "JKP2", 4) == 0;
    if ((!extended && std::memcmp(header.magic, "LDP1", 4) != 0) || header.rooms == 0 || header.rooms > maxRooms ||
        header.spawnX >= platformer::roomWidth ||
        header.spawnY >= header.rooms * platformer::roomHeight)
        return false;

    const auto mapBytes = std::size_t(header.rooms) * platformer::roomRows * sizeof(rows[0]);
    const auto animationBytes = (richSprites ? AnimationCount : Touchdown) * sizeof(Animation);
    const auto soundBytes = std::size_t(richSprites ? SoundCount : Drop) * soundSamples * sizeof(sounds[0]);
    const auto stageBytes = header.rooms * sizeof(scenery[0]);
    // Compute layout in a wide type; narrow only after checking the file ABI.
    std::uint64_t metadataBytes = sizeof(header) + animationBytes + soundBytes + atlasBytes() + mapBytes;
    if (richSprites)
        metadataBytes += sizeof(sprites) + mapBytes * 2 + stageBytes;
    if (extended)
        metadataBytes += sizeof(Extension) + header.rooms * sizeof(RoomInfo);
    constexpr std::uint32_t pageBytes = pagePixels * sizeof(std::uint16_t);
    std::uint64_t expected = metadataBytes + std::uint64_t(header.rooms) * pageBytes;
    if (expected > source.size)
        return false;
    pagesOffset = static_cast<std::uint32_t>(metadataBytes);

    std::uint32_t offset = sizeof(header);
    const auto readBlock = [&](void* destination, std::size_t bytes) {
        if (offset > pagesOffset || bytes > pagesOffset - offset)
            return false;
        if (!source.read(source.context, offset, destination, bytes))
            return false;
        offset += static_cast<std::uint32_t>(bytes);
        return true;
    };
    if (!readBlock(animations.data(), animationBytes) ||
        !readBlock(sounds.data(), soundBytes) ||
        !readBlock(atlas.data(), atlasBytes()))
        return false;
    dropSound = false;
    if (richSprites) {
        for (int i = Drop * soundSamples; i < SoundCount * soundSamples; ++i)
            dropSound |= sounds[i] != 0;
        if (!readBlock(sprites.data(), sizeof(sprites)))
            return false;
        for (const auto& sprite : sprites) {
            if (sprite.u + sprite.width > atlasWidth || sprite.v + sprite.height > atlasWidth ||
                sprite.pivotX > sprite.width || sprite.pivotY > sprite.height ||
                (sprite.width == 0) != (sprite.height == 0))
                return false;
        }
    } else {
        animations[Touchdown] = {};
        sprites.fill({});
        for (int i = 0; i < 16; ++i)
            sprites[i] = {std::uint16_t(i % 4 * spriteSize), std::uint16_t(i / 4 * spriteSize),
                          spriteSize, spriteSize, spriteSize / 2, spriteSize};
    }
    const auto defined = [&](unsigned int id) { return id < sprites.size() && sprites[id].width; };
    if (!readBlock(rows.data(), mapBytes) ||
        (richSprites && (!readBlock(slopeRight.data(), mapBytes) || !readBlock(slopeLeft.data(), mapBytes))))
        return false;
    bool anySlope = false;
    for (unsigned int i = 0; richSprites && i < header.rooms * platformer::roomRows; ++i) {
        const auto right = slopeRight[i], left = slopeLeft[i];
        if (((rows[i] | right | left) >> platformer::roomColumns) ||
            (right & left) || ((right | left) & rows[i]))
            return false;
        anySlope |= (right | left) != 0;
    }
    for (int index = 0; index < (richSprites ? AnimationCount : Touchdown); ++index) {
        const auto& animation = animations[index];
        if (animation.count == 0 || animation.count > maxAnimationFrames || animation.loop > 1 ||
            (index == Touchdown && animation.loop))
            return false;
        for (unsigned int i = 0; i < animation.count; ++i) {
            if (!defined(animation.frames[i].cell) || animation.frames[i].ticks == 0)
                return false;
        }
    }

    platformer::Physics physics;
    foregroundOffsets.fill(0);
    if (extended) {
        Extension extension{};
        if (!readBlock(&extension, sizeof(extension)) ||
            !validText(extension.title, sizeof(extension.title)) ||
            !platformer::validPhysics(extension.physics) ||
            !readBlock(roomInfo.data(), header.rooms * sizeof(RoomInfo)))
            return false;
        std::memcpy(title, extension.title, sizeof(title));
        physics = extension.physics;
        for (unsigned int room = 0; room < header.rooms; ++room) {
            const auto& info = roomInfo[room];
            if (info.foreground > 1)
                return false;
            if (info.foreground) {
                if (expected > source.size || pageBytes > source.size - expected)
                    return false;
                foregroundOffsets[room] = static_cast<std::uint32_t>(expected);
                expected += pageBytes;
            }
            for (const auto& npc : info.npcs) {
                if (npc.lines > maxLines || npc.reserved || npc.x >= platformer::roomWidth ||
                    npc.y >= platformer::roomHeight || (npc.lines && !defined(npc.cell)))
                    return false;
                for (int line = 0; line < npc.lines; ++line)
                    if (!validText(npc.text[line], lineBytes))
                        return false;
            }
        }
    } else {
        std::strcpy(title, "CLASICA");
        for (unsigned int room = 0; room < header.rooms; ++room)
            roomInfo[room] = {};
    }
    if (richSprites) {
        if (!readBlock(scenery.data(), stageBytes))
            return false;
        for (unsigned int room = 0; room < header.rooms; ++room)
            for (const auto& item : scenery[room]) {
                if (!item.count)
                    continue;
                if (item.x >= platformer::roomWidth || item.y >= platformer::roomHeight ||
                    item.first + item.count > sprites.size() || !item.ticks)
                    return false;
                for (int cell = item.first; cell < item.first + item.count; ++cell)
                    if (!defined(cell))
                        return false;
            }
    } else {
        for (unsigned int room = 0; room < header.rooms; ++room)
            scenery[room] = {};
    }
    if (offset != pagesOffset || source.size != expected)
        return false;
    const platformer::World loaded{rows.data(), static_cast<int>(header.rooms), physics,
                                    anySlope ? slopeRight.data() : nullptr,
                                    anySlope ? slopeLeft.data() : nullptr};
    if (!platformer::validSpawn(loaded, static_cast<int>(header.spawnX), static_cast<int>(header.spawnY)))
        return false;
    spawn = {};
    spawn.x = static_cast<int>(header.spawnX) * platformer::unit;
    spawn.y = static_cast<int>(header.spawnY) * platformer::unit;
    world = loaded;
    reader = source;
    return true;
}

bool Pack::readRoom12(int room, std::uint16_t* bg, std::uint16_t* fg) const {
    return readRoom12(reader,room,bg,fg);
}

bool Pack::readRoom12(Reader source,int room,std::uint16_t* bg,std::uint16_t* fg) const {
    if (!source.read || source.size!=reader.size || room < 0 || room >= world.roomCount || room >= maxRooms || !bg)
        return false;
    constexpr std::uint32_t bytes = pagePixels * sizeof(std::uint16_t);
    const auto readPage = [&](std::uint64_t offset, std::uint16_t* destination) {
        return destination && offset <= source.size && bytes <= source.size - offset &&
            source.read(source.context, static_cast<std::uint32_t>(offset), destination, bytes);
    };
    const auto index = static_cast<unsigned>(room);
    if (!readPage(std::uint64_t(pagesOffset) + std::uint64_t(index) * bytes, bg))
        return false;
    return !foregroundOffsets[index] || readPage(foregroundOffsets[index], fg);
}

std::uint16_t* RoomCache::get(const Pack& pack, int room, bool& loaded) {
    loaded = false;
    if (room < 0 || room >= pack.world.roomCount)
        return nullptr;
    for (unsigned int i = 0; i < slots.size(); ++i) {
        if (slots[i].room == room) {
            next = 1 - i;
            return slots[i].pixels.data();
        }
    }

    auto& slot = slots[next];
    slot.room = -1;
    const auto bytes = sizeof(slot.pixels);
    if (!pack.reader.read(pack.reader.context, pack.pagesOffset + room * bytes,
                          slot.pixels.data(), bytes))
        return nullptr;
    slot.room = room;
    next = 1 - next;
    loaded = true;
    return slot.pixels.data();
}

const std::uint16_t* RoomCache::foreground(const Pack& pack, int room, bool& loaded) {
    loaded = false;
    if (!front || room < 0 || room >= pack.world.roomCount || !pack.foregroundOffsets[room])
        return nullptr;
    if (frontRoom != room) {
        frontRoom = -1;
        if (!pack.reader.read(pack.reader.context, pack.foregroundOffsets[room],
                              front, pagePixels * sizeof(*front)))
            return nullptr;
        frontRoom = room;
        loaded = true;
    }
    return front;
}

void RoomCache::setForegroundBuffer(std::uint16_t* buffer) {
    front = buffer;
    frontRoom = -1;
}

void RoomCache::clear() {
    frontRoom = -1;
    for (auto& slot : slots)
        slot.room = -1;
    next = 0;
}

} // namespace assets
