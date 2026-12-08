#include "checkpoint.hpp"
#include "save_io.hpp"

#include <array>

namespace checkpoint {
namespace {

// Fixed little-endian record on PSP. The second slot preserves a valid record if a write is cut short.
using Record = std::array<std::uint32_t, 5>;
constexpr std::uint32_t magic = 0x3147444c; // LDG1
constexpr const char* paths[] = {"jumpkinglet-checkpoint-a.sav", "jumpkinglet-checkpoint-b.sav"};
constexpr const char* legacyPaths[] = {"ledge-checkpoint-a.sav", "ledge-checkpoint-b.sav"};

std::uint32_t checksum(const Record& record) {
    std::uint32_t hash = 2166136261u;
    for (unsigned int field = 0; field < record.size() - 1; ++field) {
        for (unsigned int bits = 0; bits < 32; bits += 8)
            hash = (hash ^ ((record[field] >> bits) & 0xffu)) * 16777619u;
    }
    return hash;
}

bool valid(const Record& record, const platformer::World& world) {
    return record[0] == magic && record.back() == checksum(record) &&
           record[2] < platformer::roomWidth &&
           record[3] < static_cast<unsigned int>(world.roomCount * platformer::roomHeight) &&
           platformer::validSpawn(world, static_cast<int>(record[2]), static_cast<int>(record[3]));
}

} // namespace

Store::Store(const platformer::World& world) : world(world) {
    const auto readPair = [&](const char* const* pair, bool current) {
        for (int i = 0; i < 2; ++i) {
            Record record{};
            const auto status = safe14::readRecord(pair[i], record);
            if (status == safe14::Missing)
                continue;
            if (status != safe14::Valid || !valid(record, world)) {
                if (current)
                    damaged |= 1u << i;
                continue;
            }
            if (slot < 0 || safe14::newer(record[1], sequence)) {
                slot = i;
                sequence = record[1];
                position = {static_cast<int>(record[2]), static_cast<int>(record[3])};
            }
        }
    };
    readPair(paths, true);
    if (slot < 0 && !damaged)
        readPair(legacyPaths, false);
}

bool Store::restore(platformer::Player& player) const {
    if (slot < 0)
        return false;
    player = {};
    player.x = position.x * platformer::unit;
    player.y = position.y * platformer::unit;
    return true;
}

bool Store::save(Position next) {
    if (slot < 0 && damaged)
        return false;
    if (slot >= 0 && next.x == position.x && next.y == position.y)
        return true;
    if (!platformer::validSpawn(world, next.x, next.y))
        return false;

    const int nextSlot = slot == 0 ? 1 : 0;
    Record record{magic, sequence + 1, static_cast<std::uint32_t>(next.x),
                  static_cast<std::uint32_t>(next.y), 0};
    record.back() = checksum(record);
    const unsigned bit = 1u << nextSlot;
    if (damaged & bit) {
        if (!safe14::preserveDamagedRecord(paths[nextSlot]))
            return false;
        damaged &= ~bit;
    }
    if (!safe14::writeRecord(paths[nextSlot], record))
        return false;

    slot = nextSlot;
    sequence = record[1];
    position = next;
    return true;
}

} // namespace checkpoint
