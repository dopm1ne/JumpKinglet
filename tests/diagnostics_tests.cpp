#include "frame_metrics.hpp"

#include <cstdlib>

int main() {
    Diagnostics d;
    constexpr unsigned int gap = 16683;
    std::uint64_t time = 100;
    unsigned int pulses = UINT32_MAX - 30;
    if (d.ready || d.frame(time, pulses, 0, 0, 0, 0))
        return 1;
    for (unsigned int i = 0; i < Diagnostics::sampleCount; ++i) {
        const bool missed = i == 43;
        time += gap * (missed ? 2 : 1);
        pulses += missed ? 2 : 1;
        if (d.frame(time, pulses, 102, 36, 12400, 1600 + i) !=
            (i == Diagnostics::sampleCount - 1))
            return 1;
    }
    const auto& s = d.summary;
    if (!d.ready || s.p50 != gap || s.p95 != gap || s.p99 != gap || s.max != 2 * gap || s.missed != 1 ||
        s.commandMax != 1719 || s.cpu != 102 || s.ge != 36 || s.present != 12400 ||
        s.fps100 != Diagnostics::sampleCount * 100000000ull / (121 * gap))
        return 1;
    d.resetWindow();
    return d.ready || d.frame(time * 2, pulses + 500, 0, 0, 0, 0) ? 1 : 0;
}
