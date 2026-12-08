#include "psp_effects.hpp"
#include "gu_renderer.hpp"
#include "gu_sprite_batch.hpp"
#include <array>
#include <cstring>

namespace psp_effects {
void drawDust(const Dust& dust,int currentRoom,const TextureOps& ops){
        using namespace psp_viewport;
        using gu::sprite;
        const int x=dust.x,y=dust.y,room=dust.room,age=dust.age;
        const bool landing=dust.landing;
        if (age >= 14 || room != currentRoom)
            return;
        if (ops.particles) {
            sceGuEnable(GU_TEXTURE_2D); sceGuEnable(GU_BLEND);
            sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
            sceGuTexFilter(GU_NEAREST,GU_NEAREST); sceGuTexWrap(GU_CLAMP,GU_CLAMP);
            sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA); ops.bind(ops.particles,GU_PSM_4444,256,32); ops.flush();
            int frame=age*5/14; int w=screenPixels(32*platformer::unit);
            sprite(frame*32,0,frame*32+32,32,x-w/2,y-w,x-w/2+w,y);
            sceGuDisable(GU_BLEND); sceGuDisable(GU_TEXTURE_2D); return;
        }
        constexpr int spread[] = {-7, -5, -2, 2, 5, 7};
        for (int i = 0; i < 6; ++i) {
            const int dx = spread[i] * (age + 3) / 5;
            const int lift = (i % 3 + 1) * age / 2 - age * age / 18;
            const int size = age < 6 && i % 2 ? 2 : 1;
            const auto color = age < 8 && i % 2 ? 0xff9dd8f1 : 0xff718fa4;
            gu::rectangle(x + dx, y - lift - (landing ? 1 : 3), size, size, color);
        }
    }

using Glyph = std::array<unsigned char, 7>;
constexpr Glyph letters[]{
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,14}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
};

const Glyph& glyphFor(char c) {
    constexpr static Glyph numbers[]{
        {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
        {6,8,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
        {14,17,17,15,1,2,12},
    };
    constexpr static Glyph symbols[]{
        {0,0,0,0,0,4,4}, {0,0,0,0,0,4,8}, {4,4,4,4,4,0,4},
        {14,17,1,2,4,0,4}, {0,4,4,0,4,4,0}, {0,0,0,14,0,0,0}, {25,25,2,4,8,19,19}, {1,1,2,4,8,16,16}, {},
    };
    if (c >= 'A' && c <= 'Z')
        return letters[c - 'A'];
    if (c >= '0' && c <= '9')
        return numbers[c - '0'];
    constexpr char marks[] = ".,!?:-%/";
    const char* found = std::strchr(marks, c);
    return symbols[found ? found - marks : 8];
}

void label(const char* text, int y, int scale, unsigned int color, int center) {
    const int length = std::strlen(text);
    int x = center - (length * 6 - 1) * scale / 2;
    int runs = 0;
    for (const char* letter = text; *letter; ++letter) {
        if (*letter == ' ')
            continue;
        for (const unsigned int row : glyphFor(*letter))
            runs += __builtin_popcount(row & ~(row >> 1));
    }
    if (!runs)
        return;
    auto* vertices = static_cast<gu::Vertex*>(
        sceGuGetMemory(runs * 2 * sizeof(gu::Vertex)));
    int count = 0;
    for (const char* letter = text; *letter; ++letter, x += 6 * scale) {
        if (*letter == ' ')
            continue;
        const auto& glyph = glyphFor(*letter);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5;) {
                const int start = col++;
                if (!(glyph[row] & (16 >> start)))
                    continue;
                while (col < 5 && (glyph[row] & (16 >> col)))
                    ++col;
                vertices[count++] = {std::int16_t(x + start * scale),
                                     std::int16_t(y + row * scale), 0};
                vertices[count++] = {std::int16_t(x + col * scale),
                                     std::int16_t(y + (row + 1) * scale), 0};
            }
        }
    }
    sceGuColor(color);
    sceGuDrawArray(GU_SPRITES, GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   count, nullptr, vertices);
}

}
