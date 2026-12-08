#pragma once
#include "psp_viewport.hpp"
#include <cstdint>

namespace psp_effects {
struct Dust {
    int x = 0, y = 0, room = 0;
    int age = 14;
    bool landing = false;

    void emit(int playerX, int playerY, bool onLanding) {
        using namespace platformer;
        using namespace psp_viewport;
        x = screenLeft + screenPixels(playerX + bodyWidth / 2);
        room = (playerY + bodyHeight / 2) / (roomHeight * unit);
        y = screenPixels(playerY + bodyHeight - room * roomHeight * unit);
        age = 0;
        landing = onLanding;
    }

};

struct TextureOps {
    const uint16_t* particles;
    void (*bind)(const uint16_t*,int,int,int);
    void (*flush)();
};
void drawDust(const Dust& dust,int currentRoom,const TextureOps& ops);
void label(const char* text,int y,int scale,unsigned color,int center=240);
}
