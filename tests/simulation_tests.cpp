#include "simulation.hpp"
#include "asset_pack.hpp"
#include <algorithm>

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace platformer;

#define CHECK(condition)                                                        \
    do {                                                                         \
        if (!(condition)) {                                                      \
            std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);  \
            std::exit(1);                                                        \
        }                                                                        \
    } while (false)

static int apex(int charge) {
    Player player;
    const int startY = player.y;
    const int startX = player.x;
    for (int i = 0; i < charge; ++i)
        step(player, {false, true, true});
    CHECK(player.x == startX && player.y == startY);
    CHECK(player.charge == std::min(charge, maxCharge));

    step(player, {});
    CHECK(!player.grounded && player.charge == 0);
    while (player.vy < 0)
        step(player, {false, true, false});
    CHECK(player.x == startX);
    return startY - player.y;
}

static void testMovement() {
    const auto shortJump = apex(1);
    const auto fullJump = apex(maxCharge);
    CHECK(shortJump > 0 && fullJump > shortJump);
    CHECK(apex(maxCharge + 20) == fullJump);

    Player player;
    step(player, {true, true, false});
    CHECK(player.x == 80 * unit);
    step(player, {false, true, false});
    CHECK(player.x == 82 * unit && player.grounded);
    step(player, {false, false, true});
    step(player, {false, true, false});
    const int launched = player.vx;
    const int before = player.x;
    step(player, {true, false, true});
    CHECK(launched > 0 && player.vx == launched && player.x == before + launched);
    CHECK(player.charge == 0);

    const auto& lowLedge = platforms[9];
    player = {};
    player.x = (lowLedge.x + lowLedge.width) * tilePixels * unit - unit;
    player.y = (lowLedge.room * roomHeight + lowLedge.y * tilePixels) * unit - bodyHeight;
    step(player, {false, true, false});
    CHECK(!player.grounded && player.vy > 0);
}

static void testCollisions() {
    Player wall;
    wall.x = unit;
    wall.y -= 100 * unit;
    wall.grounded = false;
    wall.vx = -4 * unit;
    step(wall, {true, false, false});
    CHECK(wall.x == 0 && wall.vx == 3 * unit);
    step(wall, {});
    CHECK(wall.x == 3 * unit);

    const auto& ledge = platforms[9];
    const int ledgeX = ledge.x * tilePixels * unit;
    const int ledgeY = (ledge.room * roomHeight + ledge.y * tilePixels) * unit;
    Player side;
    side.grounded = false;
    side.x = ledgeX - bodyWidth - unit;
    side.y = ledgeY;
    side.vx = 4 * unit;
    step(side, {});
    CHECK(side.x + bodyWidth == ledgeX && side.vx == -3 * unit);

    Player underside;
    underside.grounded = false;
    underside.x = ledgeX + unit;
    underside.y = ledgeY + 10 * unit;
    underside.vy = -12 * unit;
    step(underside, {});
    CHECK(underside.y == ledgeY + 8 * unit && underside.vy == 0);
    step(underside, {});
    CHECK(underside.vy > 0);

    Player landing;
    landing.grounded = false;
    landing.x = ledgeX;
    landing.y = ledgeY - bodyHeight - 10 * unit;
    landing.vy = 15 * unit;
    step(landing, {});
    CHECK(landing.grounded && landing.y + bodyHeight == ledgeY);
    CHECK(landing.vy == 0 && landing.recovery > 0);
    const auto x = landing.x;
    step(landing, {false, true, true});
    CHECK(landing.x == x && landing.charge == 0);
}

struct Jump { int walk, hold, direction; };

static void testRoute(const World& world, Player spawn) {
    constexpr Jump route[] = {
        {0, 23, 1}, {0, 27, 1}, {31, 36, -1}, {4, 36, -1}, {4, 35, -1},
        {0, 34, -1}, {0, 26, 1}, {0, 24, 1}, {7, 35, -1}, {0, 29, -1},
    };
    auto current = spawn;
    auto replay = spawn;
    const auto tick = [&](Input input) {
        step(current, input, world);
        step(replay, input, world);
        CHECK(current.x == replay.x && current.y == replay.y);
        CHECK(current.vx == replay.vx && current.vy == replay.vy);
        CHECK(current.charge == replay.charge && current.recovery == replay.recovery);
        CHECK(current.grounded == replay.grounded);
    };
    int index = static_cast<int>(platforms.size()) - 1;
    CHECK(roomOf(current) == 2);
    for (const auto jump : route) {
        for (int i = 0; i < jump.walk; ++i)
            tick({false, true, false});
        for (int i = 0; i < jump.hold; ++i)
            tick({false, false, true});
        tick({jump.direction < 0, jump.direction > 0, false});
        CHECK(!current.grounded);
        for (int i = 0; i < 120 && !current.grounded; ++i)
            tick({});

        const auto& ledge = platforms[--index];
        CHECK(current.grounded && roomOf(current) == ledge.room);
        CHECK(current.y + bodyHeight == (ledge.room * roomHeight + ledge.y * tilePixels) * unit);
        CHECK(current.x >= ledge.x * tilePixels * unit);
        CHECK(current.x + bodyWidth <= (ledge.x + ledge.width) * tilePixels * unit);
    }

    Player falling;
    falling.x = 440 * unit;
    falling.y = 310 * unit;
    falling.grounded = false;
    int previousRoom = roomOf(falling);
    int transitions = 0;
    for (int i = 0; i < 150 && !falling.grounded; ++i) {
        step(falling, {}, world);
        const int room = roomOf(falling);
        if (room != previousRoom) {
            CHECK(room == previousRoom + 1);
            CHECK(falling.x == 440 * unit && falling.vy > 0);
            ++transitions;
        }
        previousRoom = room;
    }
    CHECK(transitions == 2 && roomOf(falling) == 2 && falling.grounded);
}

static void testExactIntegration() {
    Player player;
    constexpr int charge = 18;
    for (int i = 0; i < charge; ++i)
        step(player, {true, false, true});
    const auto start = player;
    const auto& physics = demoWorld().physics;
    step(player, {false, true, false});
    CHECK(player.x - start.x == physics.jumpX + charge * physics.chargeX);
    CHECK(player.y - start.y == -(physics.jumpY + charge * physics.chargeY));
    CHECK(player.vy == player.y - start.y + physics.gravity);

    constexpr int rooms = 64;
    static constexpr std::array<std::uint64_t, roomRows * rooms> empty{};
    const World tower{empty.data(), rooms};
    Player falling;
    falling.x = 80 * unit;
    falling.y = 100 * unit;
    falling.grounded = false;
    int crossed = 0;
    bool terminal = false;
    for (int i = 0; i < 2000 && roomOf(falling) < 63; ++i) {
        const int before = roomOf(falling);
        step(falling, {}, tower);
        CHECK(falling.vy <= physics.terminal && falling.vy >= 0);
        terminal |= falling.vy == physics.terminal;
        if (roomOf(falling) != before) {
            CHECK(roomOf(falling) == before + 1);
            ++crossed;
        }
    }
    CHECK(terminal && crossed == 63);
}

static bool readFile(void* context, std::uint32_t offset, void* buffer, std::size_t bytes) {
    auto* file = static_cast<std::FILE*>(context);
    return std::fseek(file, offset, SEEK_SET) == 0 && std::fread(buffer, 1, bytes, file) == bytes;
}

static void testCampaign(const char* path) {
    auto* file = std::fopen(path, "rb");
    CHECK(file && std::fseek(file, 0, SEEK_END) == 0);
    const auto bytes = std::ftell(file);
    CHECK(bytes > 0);
    static assets::Pack pack;
    CHECK(pack.load({file, readFile, static_cast<std::uint32_t>(bytes)}));
    CHECK(std::strcmp(pack.title, "TORRE DE LA LUNA") == 0);
    CHECK(pack.world.roomCount == 3 && pack.atlasWidth == 256 && pack.atlasBytes() == 262144);
    CHECK(pack.dropSound && pack.animations[assets::Touchdown].count == 2);
    CHECK(pack.sprites[16].width == 10 && pack.sprites[16].pivotY == 18);
    const auto& torch = pack.sprites[16];
    const unsigned int u = torch.u + 4, v = torch.v;
    const auto offset = ((v / 8) * 64 + u / 4) * 128 + (v % 8) * 16 + (u % 4) * 4;
    const auto* pixels = reinterpret_cast<const unsigned char*>(pack.atlas.data());
    CHECK(pixels[offset] == 235 && pixels[offset+1] == 181 &&
          pixels[offset+2] == 86 && pixels[offset+3] == 177);
    CHECK(pack.scenery[0][0].first == 16 && pack.scenery[1][0].count == 3);
    CHECK(pack.roomInfo[2].npcs[0].lines == 2);

    static assets::RoomCache cache;
    alignas(64) static std::uint16_t foreground[assets::pagePixels];
    cache.setForegroundBuffer(foreground);
    for (int i = 0; i < 3; ++i) {
        bool changed;
        CHECK(cache.get(pack, i, changed) && changed);
        auto* front = cache.foreground(pack, i, changed);
        CHECK((front != nullptr) == (i == 2));
    }
    auto walker = pack.spawn;
    const auto floor = walker.y;
    for (int i = 0; i < 16; ++i)
        step(walker, {false, true, false}, pack.world);
    CHECK(walker.grounded && walker.y == floor - 8 * unit);
    for (int i = 0; i < 4; ++i)
        step(walker, {false, true, false}, pack.world);
    CHECK(walker.grounded && walker.y == floor);
    auto airborne = pack.spawn;
    airborne.x = 108 * unit;
    airborne.y -= 36 * unit;
    airborne.grounded = false;
    airborne.vy = 15 * unit;
    for (int i = 0; i < 5 && !airborne.grounded; ++i)
        step(airborne, {}, pack.world);
    CHECK(airborne.grounded && airborne.y == floor - 4 * unit);
    testRoute(pack.world, pack.spawn);
    CHECK(std::fclose(file) == 0);
}

int main(int argc, char** argv) {
    if (argc == 2) {
        testCampaign(argv[1]);
        return 0;
    }
    CHECK(argc == 1);
    testMovement();
    testCollisions();
    testRoute(demoWorld(), {});
    testExactIntegration();
}
