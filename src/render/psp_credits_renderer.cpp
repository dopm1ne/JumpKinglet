#include "psp_credits_renderer.hpp"
#include "psp_viewport.hpp"
#include "cinematic_credits.hpp"
#include <pspgu.h>
#include <cstring>

namespace psp_credits {
// Credits are drawn over the observed flight, not appended as another roll.
// Names/roles are recovered from the supplied reference. Font, translated
// role labels and inferred card start remain provisional.
// Cache the layout of one card; issue one batch per font instead of one per line.
static void drawBatch(const credit_render::Vertex* vertices, unsigned count,
                      const uint16_t* textureData, int height, unsigned alpha,
                      const TextureOps& ops) {
    if (!count) return;
    ops.begin(textureData, 128, height);
    if (alpha < 255) {
        sceGuColor((alpha << 24) | 0xffffffu);
        sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    }
    const auto bytes = count * sizeof(*vertices);
    auto* destination = sceGuGetMemory(static_cast<int>(bytes));
    std::memcpy(destination, vertices, bytes);
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   static_cast<int>(count), nullptr, destination);
    sceGuColor(0xffffffff);
    ops.end();
}
void draw(unsigned tick, bool batch, const ui20::Data* fonts, credit_render::Layout& cache, const TextureOps& ops){
    using namespace psp_viewport;
    const auto sample=credits261::sample(tick);
    if(!sample.visible)return;
    struct Card {const char* heading;const char* lines[5];};
    static constexpr Card cards[]={
        {"NEXILE",{"Erik Säll","Felix Wahlström","Eric Osana","Theo Unland Karlsson",nullptr}},
        {"IN COLLABORATION",{"Thörnlund & Eklöf Sound","Nils Eklöf","Elias Thörnlund",nullptr,nullptr}},
        {"ERIK SÄLL",{"Game Director","Programming","Level Design","Animation","Sound Effects"}},
        {"FELIX WAHLSTRÖM",{"Art Director","Character Design","Animation","Assistant Level Design",nullptr}},
        {"ERIC OSANA",{"Level Design","Business Manager",nullptr,nullptr,nullptr}},
        {"THEO UNLAND KARLSSON",{"Level Design","Technical Manager","QA",nullptr,nullptr}},
        {"NILS EKLÖF",{"Music","Ambience","Sound Effects",nullptr,nullptr}},
        {"ELIAS THÖRNLUND",{"Music","Ambience","Sound Effects",nullptr,nullptr}},
        {"SPECIAL THANKS TO",{"Thomas Härdin","Wilhelm Ohrås",nullptr,nullptr,nullptr}}
    };
    static_assert(sizeof(cards)/sizeof(*cards)==credits261::count);
    const auto& c=cards[sample.index];
    const int y=screenPixels(255*platformer::unit)-8;
    if(batch&&fonts){
        if(cache.card!=sample.index||cache.font!=fonts){
            cache.card=sample.index;cache.font=fonts;cache.headings=cache.bodies=0;
            credit_render::appendLine(c.heading, y, 240, roomScreenWidth-16,
                fonts->metrics[0u], cache.heading, cache.headings);
            for(unsigned i=0;i<5&&c.lines[i];++i)
                credit_render::appendLine(c.lines[i], y+16+int(i)*12, 240, roomScreenWidth-16,
                    fonts->metrics[1u], cache.body, cache.bodies);
        }
        drawBatch(cache.heading.data(),cache.headings,fonts->menu,256,sample.alpha,ops);
        drawBatch(cache.body.data(),cache.bodies,fonts->small,128,sample.alpha,ops);
        return;
    }
    ops.line(c.heading,y,240,roomScreenWidth-16,true,sample.alpha);
    for(unsigned i=0;i<5&&c.lines[i];++i)
        ops.line(c.lines[i],y+16+int(i)*12,240,roomScreenWidth-16,false,sample.alpha);
}

}
