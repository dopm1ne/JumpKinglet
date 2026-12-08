#pragma once

#include "cinematic_actor_preview.hpp"
#include "cinematic_sky_preview.hpp"
#include "cinematic_wear.hpp"
#include "vram_pages.hpp"

namespace psp_ending {
// Caller owns the GU list, textures and residency. All data stay immutable
// until the caller synchronizes GE. Null resident selects RAM.
struct Scene {
    const uint16_t* page;
    const uint16_t* front;
    const cinematic257::preview::Data* actor;
    const cinematic257::sky::Data* sky;
    const cinematic_wear::Data* wearData;
    const render_cache::VramPages* resident;
    unsigned tick,wearMask;
};
struct TextureOps {
    void (*bind)(const uint16_t*,int,int,int);
    void (*flush)();
};
struct Result { unsigned actors=0,wear[2]{}; };
Result draw(const Scene& scene,const TextureOps& ops);
} // namespace psp_ending
