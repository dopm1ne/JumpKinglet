#include "psp_menu_details.hpp"
#include "outfits.hpp"
#include "pause_layers.hpp"
#include <cstdio>

namespace psp_menu_details {
using M=experience13::Menu;
using F=psp_text::Font201;
using A=psp_text::Align201;
void rows(ui202::Panel p,const char* const* rows,int count,int selected,bool active,F font,int extra,bool adaptive,const ui20::Data* fonts,const Ops& ops) {
    p.h=std::min(p.h,count*ui202::rowStep+10+extra);ops.panel(p);
    for(int i=0;i<count;++i){
        const int y=ui202::rowY(p,i);
        if(i==selected)ops.arrow(p.x+7,y+5,active);
        const int nudge=active&&i==selected?ui202::textOffset(0):0;
        const int limit=p.w-32-nudge;
        auto face=font;
        if(adaptive&&fonts){
            char32_t glyphs[ui20::pageCapacity];
            const auto n=ui20::decodeLabel(rows[i],glyphs,ui20::pageCapacity);
            if(ui20::width(fonts->metrics[unsigned(font)],glyphs,n)>limit&&
               ui20::width(fonts->metrics[unsigned(F::Small)],glyphs,n)<=limit)face=F::Small;
        }
        ops.text(rows[i],y,p.x+24+nudge,limit,face,A::Left,active?0xffffff:0x999999,255);
    }
}

ui202::Panel child(const ui202::Panel& parent,int selected,const char* const* rows,int count,int extra,const ui20::Data* fonts){
    int widest=0;
    const auto& metrics=fonts?fonts->metrics[0]:ui20::bitmapMetrics;
    for(int i=0;i<count;++i){
        char32_t glyphs[ui20::pageCapacity];
        const unsigned n=ui20::decodeLabel(rows[i],glyphs,ui20::pageCapacity);
        widest=std::max(widest,ui20::width(metrics,glyphs,n));
    }
    return pause_ui::childPanel(parent,selected,widest,count,extra);
}
void stats(ui202::Panel p,const char* campaign,const session09::Stats& st,bool spanish,const Ops& ops){
    const auto tr=[&](const char* en,const char* es){return ui20::translate(spanish,en,es);};
    ops.panel(p);char line[80];const unsigned sec=st.ticks/60;
    const auto row=[&](const char* s,int i,unsigned color){ops.text(s,menu_details::statsY(p,i),p.x+12,p.w-24,F::Menu,A::Left,color,255);};
    row(campaign,0,0xffffff);
    std::snprintf(line,sizeof(line),tr("Time: %uh %02um %02us","Tiempo: %uh %02um %02us"),sec/3600,sec/60%60,sec%60);row(line,1,0xb0b0b0);
    std::snprintf(line,sizeof(line),tr("Jumps: %u","Saltos: %u"),unsigned(st.jumps));row(line,2,0xb0b0b0);
    std::snprintf(line,sizeof(line),tr("Falls: %u","Caídas: %u"),unsigned(st.falls));row(line,3,0xb0b0b0);
}
void draw(const Context& c,const Ops& ops){
    const auto tr=[&](const char* en,const char* es){return ui20::translate(c.spanish,en,es);};
    const int creditPage=std::clamp(c.creditPage,0,int(ui202::creditPages)-1);
    const auto p=menu_details::panel(c.paused,c.root,c.parent,c.page,creditPage);
    const int center=p.x+p.w/2;
    auto label=[&](const char* text,int y,F font=F::Menu,unsigned rgb=0xffffff){
        ops.text(text,p.y+y,center,p.w-24,font,A::Center,rgb,255);
    };
    auto left=[&](const char* text,int y,F font=F::Menu,unsigned rgb=0xffffff){
        ops.text(text,p.y+y,p.x+12,p.w-24,font,A::Left,rgb,255);
    };
    if(c.page==M::Summary){
        stats(p,c.campaign,c.stats,c.spanish,ops);
        label(tr("Current run","Partida actual"),79,F::Small,0xaaaaaa);
    }else{
        ops.panel(p);
        if(c.page==M::Inventory){
            label(tr("Inventory","Inventario"),7);
            const char* names[]={tr("Cap","Gorra"),tr("Gold ring","Anillo de oro"),tr("Shoes","Zapatos"),tr("Crown","Corona")};
            for(unsigned i=0;i<4;++i){
                const int y=p.y+26+int(i)*20;
                if(c.selected==int(i))ops.arrow(p.x+8,y+5,true);
                const char* state=!outfit251::owned(c.stats,i)?tr("Not found","Sin obtener"):i==outfit251::Ring?tr("Owned","Obtenido"):outfit251::enabled(c.stats,c.disabledOutfits,i)?tr("Equipped","Equipado"):tr("Unequipped","Desequipado");
                const int leftW=(p.w-44)/2;
                ops.text(names[i],y,p.x+22,leftW,F::Small,A::Left,0xffffff,255);
                ops.text(state,y,p.x+p.w-12,p.w-44-leftW,F::Small,A::Right,0xcccccc,255);
            }
            label(tr("X / Square: toggle","X / Cuadrado: equipar"),108,F::Small,0xaaaaaa);
        }else if(c.page==M::Attribution){
            label(tr("Attribution","Atribución"),7);
            left("Fonts: Jeti (fontenddev.com)",27,F::Small);
            left("Eishiya / LanaPixel",43,F::Small);
            left(ui202::authorCredit(),59,F::Small,0xaaaaaa);
        }else if(creditPage==2){
            label(tr("PSP edition","Edición PSP"),7);
            label(ui202::authorCredit(),27,F::Small);
            label(tr("Original game by Nexile","Juego original de Nexile"),44,F::Small,0xaaaaaa);
        }else{
            label(tr("Original game - Nexile","Juego original - Nexile"),7);
            const char* names[]={"Erik Säll","Felix Wahlström","Eric Osana","Theo Unland Karlsson","Nils Eklöf","Elias Thörnlund","Andrea Seppi","Joshua Leland"};
            const char* roles[]={tr("Game Director, Programming, Animation, Level Design, Sound Effects","Dirección, programación, animación, diseño de niveles, efectos"),tr("Art Director, Character & Background Design, Animation, Level Design","Dirección de arte, personajes y fondos, animación, diseño de niveles"),tr("Level Design, Business Manager","Diseño de niveles, gestión comercial"),tr("Level Design, Tech/Software Manager, Quality Assurance","Diseño de niveles, tecnología y software, control de calidad"),tr("Music, Ambience, Sound Effects","Música, ambiente, efectos de sonido"),tr("Music, Ambience, Sound Effects","Música, ambiente, efectos de sonido"),tr("Programming, Workshop implementation, JumpKingPlus integration","Programación, implementación de Workshop, integración de JumpKingPlus"),tr("Programming","Programación")};
            const auto& metrics=c.fonts?c.fonts->metrics[unsigned(F::Small)]:ui20::bitmapMetrics;
            for(int j=0;j<4;++j){
                const int i=j+4*creditPage,y=menu_details::creditY(p,j);
                ops.text(names[i],y,p.x+12,p.w-24,F::Menu,A::Left,0xffffff,255);
                char32_t chars[ui20::pageCapacity];const unsigned n=ui20::decodeLabel(roles[i],chars,ui20::pageCapacity);
                const auto lines=ui20::wrap(metrics,chars,n,p.w-24);
                for(unsigned k=0;k<std::min(2u,lines.count);++k){
                    const auto& row=lines.rows[k];
                    // On narrow screens show truncation explicitly rather than
                    // letting the next credit row overlap.
                    char32_t line[ui20::pageCapacity];unsigned len=row.end-row.start;
                    for(unsigned t=0;t<len;++t)line[t]=chars[row.start+t];
                    if(k==1&&lines.count>2&&len)line[len-1]=U'…';
                    len=ui20::fit(metrics,line,len,p.w-24);
                    ops.glyphs(line,len,len,y+14+int(k)*10,p.x+12,F::Small,A::Left,255,0xaaaaaa,false);
                }
            }
        }
    }
    const int y=menu_details::footerY(p);
    if(c.page!=M::Inventory||c.selected==4)ops.arrow(p.x+8,y+5,true);
    ops.text(c.page==M::Credits&&creditPage<int(ui202::creditPages)-1?tr("Next","Siguiente"):tr("Back","Volver"),y,p.x+23,p.w-55,F::Small,A::Left,0xffffff,255);
    if(c.page==M::Credits){
        char number[24];std::snprintf(number,sizeof(number),"%u/%u",static_cast<unsigned>(creditPage+1),ui202::creditPages);
        ops.text(number,y,p.x+p.w-12,40,F::Small,A::Right,0x999999,255);
    }
}
}
