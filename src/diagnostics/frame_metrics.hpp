#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

struct Diagnostics {
    static constexpr unsigned int sampleCount = 120;
    struct Summary {
        unsigned int fps100 = 0, p50 = 0, p95 = 0, p99 = 0, max = 0, missed = 0;
        unsigned int cpu = 0, ge = 0, present = 0, commandMax = 0;
    } summary;

    bool enabled = false;
    bool ready = false;
    unsigned int roomLoad = 0, campaignLoad = 0;
    unsigned int cacheHits=0,cacheMisses=0,prefetches=0,droppedTicks=0,cpuMHz=0;
    unsigned int freeKiB = 0, largestKiB = 0;

    void resetWindow() {
        ready = false;
        count = missed = commandMax = 0;
        elapsed = cpu = ge = present = 0;
        previous = 0;
    }

    bool frame(std::uint64_t time, unsigned int vblank, unsigned int submitted,
               unsigned int waited, unsigned int flip, unsigned int commands) {
        if (previous && time > previous) {
            const auto gap = time - previous;
            frames[count++] = static_cast<unsigned int>(std::min<std::uint64_t>(gap, UINT32_MAX));
            elapsed += gap;
            cpu += submitted;
            ge += waited;
            present += flip;
            commandMax = std::max(commandMax, commands);
            const auto pulses = vblank - lastVblank;
            if (pulses > 1)
                missed += pulses - 1;
        }
        previous = time;
        lastVblank = vblank;
        if (count != sampleCount)
            return false;

        std::sort(frames.begin(), frames.end());
        const auto at = [&](unsigned int p) { return frames[(sampleCount * p + 99) / 100 - 1]; };
        summary = {static_cast<unsigned int>(sampleCount * 100000000ull / elapsed),
                   at(50), at(95), at(99), frames.back(), missed,
                   static_cast<unsigned int>(cpu / count), static_cast<unsigned int>(ge / count),
                   static_cast<unsigned int>(present / count), commandMax};
        ready = true;
        count = missed = commandMax = 0;
        elapsed = cpu = ge = present = 0;
        return true;
    }

private:
    std::array<unsigned int, sampleCount> frames{};
    std::uint64_t previous = 0, elapsed = 0, cpu = 0, ge = 0, present = 0;
    unsigned int lastVblank = 0, count = 0, missed = 0, commandMax = 0;
};
