#include "checkpoint.hpp"

#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #expr); \
    std::exit(1); } } while (false)

int main() {
    constexpr char a[] = "jumpkinglet-checkpoint-a.sav";
    constexpr char b[] = "jumpkinglet-checkpoint-b.sav";
    constexpr char damaged[] = "jumpkinglet-checkpoint-b.sav.damaged";
    std::remove(a);
    std::remove(b);
    std::remove(damaged);
    const auto& world = platformer::demoWorld();
    platformer::Player player;
    const checkpoint::Position start{80, 1040};
    const checkpoint::Position upper{120, 80};
    checkpoint::Store store(world);
    CHECK(!store.restore(player));
    CHECK(!store.save({-1, 0}));
    CHECK(store.save(start));
    CHECK(store.save(upper));
    CHECK(checkpoint::Store(world).restore(player));
    CHECK(platformer::roomOf(player) == 0 && player.x == upper.x * platformer::unit);

    std::FILE* torn = std::fopen(b, "wb");
    CHECK(torn && std::fputc('L', torn) != EOF && std::fclose(torn) == 0);
    checkpoint::Store recovered(world);
    CHECK(recovered.restore(player));
    CHECK(player.x == start.x * platformer::unit && player.y == start.y * platformer::unit);
    CHECK(recovered.save(upper));
    std::FILE* preserved = std::fopen(damaged, "rb");
    CHECK(preserved && std::fgetc(preserved) == 'L' && std::fgetc(preserved) == EOF);
    CHECK(std::fclose(preserved) == 0);
    CHECK(std::remove(damaged) == 0);
    CHECK(checkpoint::Store(world).restore(player));
    CHECK(player.y == upper.y * platformer::unit);
    constexpr char oldA[] = "ledge-checkpoint-a.sav";
    constexpr char oldB[] = "ledge-checkpoint-b.sav";
    CHECK(std::rename(a, oldA) == 0 && std::rename(b, oldB) == 0);
    CHECK(checkpoint::Store(world).restore(player) && player.y == upper.y * platformer::unit);
    torn = std::fopen(a, "wb");
    CHECK(torn && std::fputc('?', torn) != EOF && std::fclose(torn) == 0);
    checkpoint::Store invalid(world);
    CHECK(!invalid.restore(player));
    CHECK(!invalid.save(start));
    CHECK(std::remove(a) == 0);
    CHECK(std::remove(oldA) == 0 && std::remove(oldB) == 0);
}
