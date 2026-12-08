#pragma once

#include <pspdisplay.h>
#include <pspgu.h>
#include <cstdint>
#include "vram_pages.hpp"

namespace gu {

struct Vertex {
    std::int16_t x, y, z;
};

static inline void rectangle(int x, int y, int w, int h,
                             unsigned int color) {
    auto* v = static_cast<Vertex*>(
        sceGuGetMemory(2 * sizeof(Vertex)));

    v[0] = {
        static_cast<short>(x),
        static_cast<short>(y), 0
    };

    v[1] = {
        static_cast<short>(x+w),
        static_cast<short>(y+h), 0
    };

    sceGuColor(color);

    sceGuDrawArray(
        GU_SPRITES,
        GU_VERTEX_16BIT | GU_TRANSFORM_2D,
        2, nullptr, v
    );
}

// Preserve the benchmark's original inlined GU setup.
[[gnu::always_inline]] static inline void init(void* list) {
    sceGuInit();

    sceGuStart(GU_DIRECT, list);

    sceGuDrawBuffer(GU_PSM_5650,
                    reinterpret_cast<void*>(0), 512);

    sceGuDispBuffer(480, 272,
                    reinterpret_cast<void*>(render_cache::frameBytes),
                    512);

    sceGuOffset(2048-240, 2048-136);
    sceGuViewport(2048, 2048, 480, 272);
    sceGuScissor(0, 0, 480, 272);

    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDisable(GU_BLEND);
    sceGuDisable(GU_CULL_FACE);

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

} // namespace gu
