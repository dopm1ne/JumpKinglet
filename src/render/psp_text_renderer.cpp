#include "psp_text_renderer.hpp"
#include "gu_sprite_batch.hpp"
#include "menu_layout.hpp"
#include "hud.hpp"

namespace psp_text {
using gu::SpriteBatch;
namespace {

void appendGlyphs(SpriteBatch& batch, const ui20::Metrics& metrics, const char32_t* text,
                  unsigned count, int x, int y, unsigned scaleQ8, bool logicalMenu) {
    int pen = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto& glyph = metrics[ui20::glyphIndex(text[i])];
        pen += i ? glyph.spacing + glyph.left : std::max(0, int(glyph.left));
        if (text[i] != ' ' && glyph.w && glyph.h) {
            int left = x + ui20::scaled(pen + glyph.cx, scaleQ8);
            int top = y + ui20::scaled(glyph.cy, scaleQ8);
            int right = x + ui20::scaled(pen + glyph.cx + glyph.w, scaleQ8);
            int bottom = y + ui20::scaled(glyph.cy + glyph.h, scaleQ8);
            if (logicalMenu) {
                left = ui202::pc278::x(left);
                right = ui202::pc278::x(right);
                top = ui202::pc278::scale(top);
                bottom = ui202::pc278::scale(bottom);
            }
            batch.add(glyph.x, glyph.y, glyph.x + glyph.w, glyph.y + glyph.h,
                      left, top, right, bottom);
        }
        pen += glyph.body + glyph.right;
    }
}

} // namespace

void draw(const ui20::Data* fonts,const Ops& ops,const char32_t* text,unsigned total,unsigned visible,int y,
          int anchor,Font201 font,Align201 align,unsigned opacity,unsigned rgb,bool logicalMenu,unsigned scaleQ8) {
    if(!text)return;
    total=std::min(total,ui20::pageCapacity);visible=std::min(visible,total);
    opacity=std::min(opacity,255u);
    if (!total || !visible || !opacity) return;
    if (!fonts) {
        if(logicalMenu){anchor=ui202::pc278::x(anchor);y=ui202::pc278::scale(y);}
        char fallback[ui20::pageCapacity+1]{};
        for (unsigned i=0; i<visible; ++i) fallback[i]=ui20::asciiFallback(text[i]);
        const int x = align==Align201::Right ? anchor-int(total)*6 : anchor;
        if (font==Font201::Dialogue) {
            ops.bitmap(fallback,y,1,0xfff7f4e8,
                  align==Align201::Center?anchor:x+int(visible)*3);
        } else ops.legacy(fallback,y,1,x,align!=Align201::Center,opacity);
        return;
    }
    const unsigned id=static_cast<unsigned>(font);
    const uint16_t* textures[]={fonts->menu,fonts->small,fonts->title,fonts->dialogue};
    const auto& metrics=fonts->metrics[id];
    scaleQ8=std::clamp(scaleQ8,1u,256u);
    const int width=ui20::scaled(ui20::width(metrics,text,total),scaleQ8);
    const int x=anchor-(align==Align201::Center?width/2:align==Align201::Right?width:0);
    ops.begin(textures[id],128,font==Font201::Menu?256:128);
    if (opacity<255 || rgb!=0x00ffffff) {
        sceGuColor((opacity<<24)|rgb);
        sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGBA);
    }
    SpriteBatch batch{int(visible)};
    appendGlyphs(batch, metrics, text, visible, x, y, scaleQ8, logicalMenu);
    batch.draw();
    sceGuColor(0xffffffff);
    ops.end();
}

void drawGutter(const ui20::Data* fonts, const Ops& ops, const char* value,
                hud252::Gutter gutter, int y, hud252::GutterFace face, unsigned rgb) {
    if (face == hud252::GutterFace::Bitmap) {
        if (hud252::bitmapFits(value, gutter))
            ops.bitmap(value, y + 3, 1, 0xff000000 | rgb, gutter.center());
        return;
    }
    char32_t glyphs[24]{};
    const auto n = ui20::decodeLabel(value, glyphs, 24);
    const auto font = face == hud252::GutterFace::Menu ? Font201::Menu : Font201::Small;
    draw(fonts, ops, glyphs, n, n, y, gutter.center(), font, Align201::Center,
         255, rgb, false);
}

void drawIndicator(const ui20::Data* fonts,const Ops& ops,hud252::Indicator kind,int value,unsigned rgb) {
    static const ui20::Data* cachedFonts=nullptr;
    static bool initialized=false;
    static hud252::IndicatorStyle style{};
    static std::array<hud252::IndicatorCache,3> cache{};
    if(!initialized||fonts!=cachedFonts){
        initialized=true;
        cachedFonts=fonts;style=hud252::indicatorStyle(fonts);cache={};
    }
    auto& entry=cache[unsigned(kind)];
    entry.update(kind,value,fonts,style);
    if(!fonts||!style.valid){
        const auto gutter=kind==hud252::Indicator::Fps?hud252::leftGutter:hud252::rightGutter;
        const int y=kind==hud252::Indicator::Progress?hud252::indicatorMargin:hud252::indicatorBottom;
        if(hud252::bitmapFits(entry.text,gutter))
            ops.bitmap(entry.text,y+2,1,0xff000000|rgb,gutter.center());
        return;
    }
    ops.begin(style.face==0?fonts->menu:fonts->small,128,style.face==0?256:128);
    sceGuColor(0xff000000|rgb);
    sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGBA);
    SpriteBatch batch{int(entry.geometry.count)};
    for(unsigned i=0;i<entry.geometry.count;++i){
        const auto& q=entry.geometry.quads[i];
        batch.add(q.u,q.v,q.u2,q.v2,q.x,q.y,q.x2,q.y2);
    }
    batch.draw();
    sceGuColor(0xffffffff);
    ops.end();
}

void drawTimer(const ui20::Data* fonts, const Ops& ops, uint32_t ticks, bool precise) {
    char timer[24];
    hud252::timerText(timer, ticks, precise);
    char32_t glyphs[24]{};
    const unsigned count = ui20::decodeLabel(timer, glyphs, 24);
    if (!fonts) {
        ops.bitmap(timer, ui202::pc278::scale(hud252::timerY), 1, 0xffffffff,
                   ui202::pc278::x(hud252::timerX) + int(count) * 3);
        return;
    }

    const auto& metrics = fonts->metrics[unsigned(Font201::Menu)];
    ops.begin(fonts->menu, 128, 256);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuColor(0xff000000 | hud252::timerOutlineRgb);
    SpriteBatch outline(int(count * hud252::timerOutline.size()));
    for (const auto offset : hud252::timerOutline) {
        appendGlyphs(outline, metrics, glyphs, count, hud252::timerX + offset.x,
                     hud252::timerY + offset.y, 339, true);
    }
    outline.draw();

    sceGuColor(0xffffffff);
    SpriteBatch face{int(count)};
    appendGlyphs(face, metrics, glyphs, count, hud252::timerX, hud252::timerY, 339, true);
    face.draw();
    ops.end();
}

}
