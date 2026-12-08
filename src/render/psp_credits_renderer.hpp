#pragma once
#include "credit_render.hpp"

namespace psp_credits {
// Explicit UI operations; caller owns the GU list and texture-state policy.
struct TextureOps {
    void (*begin)(const uint16_t*,int,int);
    void (*end)();
    void (*line)(const char*,int,int,int,bool,unsigned);
};
void draw(unsigned tick,bool batch,const ui20::Data* fonts,
          credit_render::Layout& cache,const TextureOps& ops);
}
