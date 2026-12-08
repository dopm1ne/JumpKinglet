#include "asset_pack.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
struct File {
    std::FILE* handle;
    unsigned int reads = 0;
    std::uint64_t bytes = 0;
};

bool read(void* context, std::uint32_t offset, void* buffer, std::size_t length) {
    auto& file = *static_cast<File*>(context);
    if (std::fseek(file.handle, offset, SEEK_SET) ||
        std::fread(buffer, 1, length, file.handle) != length)
        return false;
    ++file.reads;
    file.bytes += length;
    return true;
}

void print(const char* metric, std::vector<double>& values) {
    if (values.empty())
        return;
    std::sort(values.begin(), values.end());
    const auto percentile = [&](unsigned int p) {
        return values[(values.size() * p + 99) / 100 - 1];
    };
    std::printf("%s,%zu,%.3f,%.3f,%.3f,%.3f\n", metric, values.size(), percentile(50),
                percentile(95), percentile(99), values.back());
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "Uso: %s campaign.pack\n", argv[0]);
        return 1;
    }
    File file{std::fopen(argv[1], "rb")};
    if (!file.handle || std::fseek(file.handle, 0, SEEK_END))
        return 1;
    const auto length = std::ftell(file.handle);
    if (length <= 0 || static_cast<unsigned long>(length) > UINT32_MAX)
        return 1;
    using Microseconds = std::chrono::duration<double, std::micro>;
    static assets::Pack pack;
    static assets::RoomCache cache;
    alignas(64) static std::uint16_t front[assets::pagePixels];
    cache.setForegroundBuffer(front);

    std::vector<double> headers, misses, revisits;
    constexpr int passes = 8;
    for (int pass = 0; pass < passes; ++pass) {
        auto start = Clock::now();
        if (!pack.load({&file, read, static_cast<std::uint32_t>(length)}))
            return 2;
        headers.push_back(Microseconds(Clock::now() - start).count());
        cache.clear();
        for (int room = 0; room < pack.world.roomCount; ++room) {
            bool bg, fg;
            start = Clock::now();
            if (!cache.get(pack, room, bg) || !bg)
                return 3;
            if (pack.roomInfo[room].foreground && (!cache.foreground(pack, room, fg) || !fg))
                return 3;
            misses.push_back(Microseconds(Clock::now() - start).count());
            const auto reads = file.reads;
            start = Clock::now();
            if (!cache.get(pack, room, bg) || bg)
                return 4;
            if (pack.roomInfo[room].foreground && (!cache.foreground(pack, room, fg) || fg))
                return 4;
            revisits.push_back(Microseconds(Clock::now() - start).count());
            if (reads != file.reads)
                return 4;
        }
    }

    std::printf("host_wall_clock,rooms=%d,passes=%d,reads=%u,bytes=%llu\n",
                pack.world.roomCount, passes, file.reads,
                static_cast<unsigned long long>(file.bytes));
    std::puts("metric,count,p50_us,p95_us,p99_us,max_us");
    print("pack_metadata", headers);
    print("room_miss", misses);
    print("room_hit", revisits);
    return std::fclose(file.handle) ? 1 : 0;
}
