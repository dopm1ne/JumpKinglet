#pragma once
#include "menu_details.hpp"
#include "psp_text_renderer.hpp"
#include "run_statistics.hpp"

namespace psp_menu_details {
struct Context {
    experience13::Menu::Page page;
    int selected,creditPage;
    bool spanish,paused;
    unsigned disabledOutfits;
    const session09::Stats& stats;
    const char* campaign;
    const ui20::Data* fonts;
    ui202::Panel root,parent;
};
struct Ops {
    void (*panel)(ui202::Panel);
    void (*arrow)(int,int,bool);
    void (*text)(const char*,int,int,int,psp_text::Font201,psp_text::Align201,unsigned,unsigned);
    void (*glyphs)(const char32_t*,unsigned,unsigned,int,int,psp_text::Font201,psp_text::Align201,unsigned,unsigned,bool);
};
void rows(ui202::Panel,const char* const*,int count,int selected,bool active,psp_text::Font201,int extra,bool adaptive,const ui20::Data*,const Ops&);
ui202::Panel child(const ui202::Panel&,int selected,const char* const*,int count,int extra,const ui20::Data*);
void draw(const Context&,const Ops&);
void stats(ui202::Panel,const char*,const session09::Stats&,bool,const Ops&);
}
