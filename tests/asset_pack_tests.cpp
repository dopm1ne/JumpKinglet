#include "asset_pack.hpp"

#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "%d: %s\n", __LINE__, #condition); std::exit(1); \
} } while (false)

struct File {
    std::FILE* handle;
    int reads = 0;
    bool fail = false;
};

static bool read(void* context, std::uint32_t offset, void* data, std::size_t bytes) {
    auto& file = *static_cast<File*>(context);
    ++file.reads;
    return !file.fail && std::fseek(file.handle, offset, SEEK_SET) == 0 &&
           std::fread(data, 1, bytes, file.handle) == bytes;
}

static bool readBytes(void* context, std::uint32_t offset, void* data, std::size_t bytes) {
    const auto& input = *static_cast<const std::vector<unsigned char>*>(context);
    if (offset > input.size() || bytes > input.size() - offset)
        return false;
    std::memcpy(data, input.data() + offset, bytes);
    return true;
}

static void fuzzMetadata(File& file, std::uint32_t size, std::uint32_t pagesOffset) {
    std::vector<unsigned char> original(size);
    CHECK(read(&file, 0, original.data(), original.size()));
    auto input = original;
    std::uint32_t random = 0x4a4b5032;
    const auto next = [&] {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        return random;
    };
    static assets::Pack candidate;
    for (int i = 0; i < 1024; ++i) {
        auto length = size;
        const auto offset = next() % (i % 2 ? pagesOffset : 512);
        input[offset] ^= 1u << (next() % 8);
        if (i % 4 == 0)
            length = next() % size;
        if (candidate.load({&input, readBytes, length})) {
            CHECK(length == size);
            CHECK(platformer::validSpawn(candidate.world, candidate.spawn.x / platformer::unit,
                                         candidate.spawn.y / platformer::unit));
        }
        input[offset] = original[offset];
    }
}

int main(int argc, char** argv) {
    CHECK(argc == 3);
    File file{std::fopen(argv[1], "r+b")};
    CHECK(file.handle);
    CHECK(std::fseek(file.handle, 0, SEEK_END) == 0);
    const auto size = static_cast<std::uint32_t>(std::ftell(file.handle));
    static assets::Pack pack;
    static assets::RoomCache rooms;
    CHECK(!pack.load({&file, nullptr, size}));
    CHECK(pack.world.roomCount == 0);
    CHECK(!pack.load({&file, read, size - 1}));
    CHECK(pack.load({&file, read, size}));
    CHECK(pack.world.roomCount == 3 && platformer::roomOf(pack.spawn) == 2);
    static std::array<std::uint16_t, assets::pagePixels> page{}, foreground{};
    const auto savedReader = pack.reader;
    const auto savedReads = file.reads;
    pack.reader.size = 1;
    CHECK(!pack.readRoom12(0, page.data(), foreground.data()));
    CHECK(file.reads == savedReads);
    pack.reader = savedReader;
    pack.reader.read = nullptr;
    CHECK(!pack.readRoom12(0, page.data(), foreground.data()));
    pack.reader = savedReader;
    CHECK(!pack.readRoom12(-1, page.data(), foreground.data()));
    CHECK(!pack.readRoom12(0, nullptr, foreground.data()));
    CHECK(file.reads == savedReads);
    File second{std::fopen(argv[1],"rb")};CHECK(second.handle);
    CHECK(pack.readRoom12({&second,read,size},0,page.data(),foreground.data()));
    CHECK(second.reads>0&&file.reads==savedReads);
    CHECK(!pack.readRoom12({&second,read,size-1},0,page.data(),foreground.data()));
    CHECK(std::fclose(second.handle)==0);
    CHECK(pack.atlas[0] == 0x8f00 && pack.atlas[64] == 0xf00f && pack.atlas[128] == 0x8f00);
    CHECK(pack.sounds[0] == 1234 && pack.sounds[1] == 0);
    CHECK(pack.sounds[assets::soundSamples] == -2345);
    CHECK(pack.sounds[assets::soundSamples + 1] == -1845);
    const auto& fall = pack.animations[assets::Fall];
    CHECK(fall.count == 2 && fall.loop == 0);
    CHECK(fall.frames[0].cell == 12 && fall.frames[1].ticks == 7);
    CHECK((pack.world.rows[3 * platformer::roomRows - 2] & 1) != 0);

    bool loaded;
    auto* red = rooms.get(pack, 0, loaded);
    CHECK(red && loaded && red[0] == 0x001f && red[128] == 0x001f);
    CHECK(red[assets::pageWidth * assets::pageTop] == 0x07e0);
    const auto* green = rooms.get(pack, 1, loaded);
    CHECK(green && loaded && green[0] == 0x07e0 && green != red);
    auto count = file.reads;
    CHECK(rooms.get(pack, 0, loaded) == red && !loaded && file.reads == count);
    const auto* blue = rooms.get(pack, 2, loaded);
    CHECK(blue == green && loaded && blue[0] == 0xf800 && red[0] == 0x001f);
    CHECK(!rooms.get(pack, 3, loaded) && !loaded);
    file.fail = true;
    CHECK(!rooms.get(pack, 1, loaded) && !loaded);
    file.fail = false;
    CHECK(rooms.get(pack, 1, loaded) && loaded);
    rooms.clear();
    CHECK(rooms.get(pack, 1, loaded) && loaded);

    auto player = pack.spawn;
    platformer::step(player, {false, true, false}, pack.world);
    CHECK(player.grounded && player.x > pack.spawn.x);

    CHECK(std::fseek(file.handle, 16, SEEK_SET) == 0);
    CHECK(std::fputc(0xff, file.handle) != EOF);
    CHECK(!pack.load({&file, read, size}));
    CHECK(pack.world.roomCount == 0);
    CHECK(std::fclose(file.handle) == 0);

    File external{std::fopen(argv[2], "rb")};
    CHECK(external.handle && std::fseek(external.handle, 0, SEEK_END) == 0);
    const auto externalSize = static_cast<std::uint32_t>(std::ftell(external.handle));
    CHECK(!pack.load({&external, read, externalSize - 1}));
    CHECK(pack.load({&external, read, externalSize}));
    unsigned pages = pack.world.roomCount;
    for (int room = 0; room < pack.world.roomCount; ++room)
        pages += pack.roomInfo[room].foreground;
    fuzzMetadata(external, externalSize, externalSize - pages * assets::pagePixels * sizeof(std::uint16_t));
    CHECK(std::strcmp(pack.title, "BOSQUE 1") == 0);
    CHECK(pack.atlas[0] == 0xf00f);
    CHECK(pack.roomInfo[2].npcs[0].x == 88 && pack.roomInfo[2].npcs[0].lines == 2);
    CHECK(std::strcmp(pack.roomInfo[2].npcs[0].text[0], "HOLA, VIAJERO!") == 0);
    rooms.clear();
    const auto* mix = rooms.get(pack, 0, loaded);
    CHECK(mix && loaded && mix[0] == 0x040f);
    CHECK(!rooms.foreground(pack, 0, loaded) && !loaded);
    CHECK(!rooms.foreground(pack, 2, loaded) && !loaded);
    alignas(64) static std::uint16_t frontBuffer[assets::pagePixels];
    rooms.setForegroundBuffer(frontBuffer);
    external.fail = true;
    CHECK(!rooms.foreground(pack, 2, loaded) && !loaded);
    external.fail = false;
    const auto* front = rooms.foreground(pack, 2, loaded);
    CHECK(front && loaded && front[0] == 0x80f0);
    CHECK(rooms.foreground(pack, 2, loaded) == front && !loaded);

    player = pack.spawn;
    platformer::step(player, {false, true, false}, pack.world);
    CHECK(player.x - pack.spawn.x == 1024);
    for (int i = 0; i < 6; ++i)
        platformer::step(player, {false, false, true}, pack.world);
    CHECK(player.charge == 4);
    const auto startY = player.y;
    platformer::step(player, {false, true, false}, pack.world);
    CHECK(player.y - startY == -768 && player.vy == -512 && player.vx == 256);
    CHECK(std::fclose(external.handle) == 0);
}
