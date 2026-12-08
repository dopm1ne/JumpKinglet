#pragma once
#include <pspgu.h>
#include <cstdint>

namespace gu {
struct TexturedVertex {
    std::uint16_t u, v;
    std::int16_t x, y, z;
};
static_assert(sizeof(TexturedVertex) == 10);

inline void sprite(int u0, int v0, int u1, int v1, int x0, int y0, int x1, int y1) {
    auto* v = static_cast<TexturedVertex*>(sceGuGetMemory(2 * sizeof(TexturedVertex)));
    v[0] = {std::uint16_t(u0), std::uint16_t(v0), std::int16_t(x0), std::int16_t(y0), 0};
    v[1] = {std::uint16_t(u1), std::uint16_t(v1), std::int16_t(x1), std::int16_t(y1), 0};
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   2, nullptr, v);
}

// One GE command for multiple adjacent sprites using the same bound texture.
struct SpriteBatch {
    TexturedVertex* v; int n=0, capacity;
    explicit SpriteBatch(int maxSprites):v(static_cast<TexturedVertex*>(sceGuGetMemory(2*maxSprites*sizeof(TexturedVertex)))),capacity(maxSprites){}
    void add(int u0,int v0,int u1,int v1,int x0,int y0,int x1,int y1){if(n+2>capacity*2)return;v[n++]={uint16_t(u0),uint16_t(v0),int16_t(x0),int16_t(y0),0};v[n++]={uint16_t(u1),uint16_t(v1),int16_t(x1),int16_t(y1),0};}
    void draw(){if(n)sceGuDrawArray(GU_SPRITES,GU_TEXTURE_16BIT|GU_VERTEX_16BIT|GU_TRANSFORM_2D,n,nullptr,v);}
};

} // namespace gu
