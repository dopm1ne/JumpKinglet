#pragma once
#include "ui_layout.hpp"
#include "hud_gutters.hpp"
#include "hud_indicators.hpp"

namespace psp_text {
enum class Font201 { Menu, Small, Title, Dialogue };
// Same original medieval face as the Nexile header; only the name uses
// the regular Pixolde dialogue face. Never substitute the prefix on small panels.
inline constexpr Font201 authorPrefixFace=Font201::Menu,authorNameFace=Font201::Dialogue;
enum class Align201 { Left, Center, Right };

struct Ops {
    void (*begin)(const uint16_t*,int,int);
    void (*end)();
    void (*legacy)(const char*,int,int,int,bool,unsigned);
    void (*bitmap)(const char*,int,int,unsigned,int);
};
// All resources and texture state are borrowed for the current GU list.
void draw(const ui20::Data* fonts,const Ops& ops,const char32_t* text,unsigned total,unsigned visible,int y,
          int anchor,Font201 font,Align201 align,unsigned opacity,unsigned rgb,bool logicalMenu,unsigned scaleQ8=256);

// Complete HUD numbers confined to the black sidebars. Borrow the current
// atlas and draw callbacks; never allocate or retain the caller's resources.
void drawGutter(const ui20::Data* fonts, const Ops& ops, const char* value,
                hud252::Gutter gutter, int y, hud252::GutterFace face,
                unsigned rgb = 0x00ffffff);
void drawIndicator(const ui20::Data* fonts,const Ops& ops,hud252::Indicator kind,int value,unsigned rgb=hud252::indicatorRgb);
void drawTimer(const ui20::Data* fonts, const Ops& ops, uint32_t ticks, bool precise);
}
