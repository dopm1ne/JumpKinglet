#pragma once

#include "game_session.hpp"
#include "settings.hpp"
#include <cstdio>

namespace menu_ui {
using Menu=experience13::Menu;

// Borrowed labels point only into this stack-owned object or static text.
// Copying would leave pointers to another object's formatted storage.
struct OptionRows {
    const char* rows[6]{};
    char values[3][80]{};
    int parent=0;
    int count=0;
    OptionRows()=default;
    OptionRows(const OptionRows&)=delete;
    OptionRows& operator=(const OptionRows&)=delete;

    void build(const Menu& menu,const game_settings::Config& cfg,bool compactBack){
        for(auto& row:rows)row=nullptr;
        parent=0;count=0;
        const auto tr=[&](const char* en,const char* es){return ui20::translate(cfg.spanish,en,es);};
        const char* back=compactBack?"<":tr("Back","Volver");
        switch(menu.page){
        case Menu::Graphics:
            rows[0]=cfg.parallax?tr("Parallax ON","Parallax activado"):tr("Parallax OFF","Parallax desactivado");
            if(menu.experimentalClock){
                rows[1]=menu.eco?tr("Experimental Eco","Eco experimental"):tr("Default clock","Frecuencia normal");
                rows[2]=back;count=3;
            }else{rows[1]=back;count=2;}
            break;
        case Menu::Audio:
            parent=2;count=3;
            std::snprintf(values[0],sizeof(values[0]),tr("Music: %d%%","Música: %d%%"),cfg.music);
            std::snprintf(values[1],sizeof(values[1]),tr("SFX: %d%%","Efectos: %d%%"),cfg.sfx);
            rows[0]=values[0];rows[1]=values[1];rows[2]=back;
            break;
        case Menu::InGame:
            parent=3;count=6;
            rows[0]=cfg.battery?tr("Battery visible","Batería visible"):tr("Battery hidden","Batería oculta");
            rows[1]=cfg.progress==ui20::Progress::Height?tr("Progress: Height","Progreso: altura"):
                cfg.progress==ui20::Progress::Screen?tr("Progress: Screen","Progreso: pantalla"):tr("Progress: OFF","Progreso: no");
            rows[2]=cfg.spanish?"Idioma: español":"Language: English";
            rows[3]=cfg.fps?tr("FPS: ON","FPS: Sí"):tr("FPS: OFF","FPS: No");
            rows[4]=cfg.timer==0?tr("Timer: OFF","Cronómetro: no"):cfg.timer==1?tr("Timer: Default","Cronómetro: normal"):tr("Timer: Precise","Cronómetro: preciso");
            rows[5]=back;
            break;
        case Menu::Controls:{
            parent=1;count=5;
            const char* actions[]={tr("Jump","Salto"),tr("Interact","Interactuar"),tr("Stats","Estadísticas")};
            const char* names[]={tr("Cross","Cruz"),tr("Square","Cuadrado"),tr("Triangle","Triángulo"),tr("Circle","Círculo")};
            for(unsigned i=0;i<3;++i){
                const auto physical=cfg.displayedFace(i);
                const char* name=i==0&&cfg.dualJump?(cfg.circleJump?tr("X + Circle","X + Círculo"):tr("X + Square","X + Cuadrado")):physical<4?names[physical]:"?";
                std::snprintf(values[i],sizeof(values[i]),"%s: %s",actions[i],name);
                rows[i]=values[i];
            }
            rows[3]=tr("Restore defaults","Restaurar valores");rows[4]=back;
            break;
        }
        default:break;
        }
    }
};
} // namespace menu_ui
