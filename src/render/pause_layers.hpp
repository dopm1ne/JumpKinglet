#pragma once
#include "game_session.hpp"
#include "menu_layout.hpp"
#include <array>

namespace pause_ui {
using Menu=experience13::Menu;
using Page=Menu::Page;
struct Layer {Page page=Menu::Pause;int selected=0;};
struct Stack {
    std::array<Layer,3> layers{};
    unsigned count=0;
    constexpr void push(Page p,int sel){if(count<layers.size())layers[count++]={p,sel};}
};
// A bounded view of the existing navigation state. The original menu routes
// uniquely identify every parent; no duplicate mutable stack or heap storage.
inline Stack stack(const Menu& menu){
    Stack out{};
    if(!menu.pauseBackdrop())return out;
    const auto page=menu.page;
    if(page==Menu::Pause){out.push(page,menu.selected);return out;}
    const bool options=page==Menu::Options||page==Menu::Graphics||page==Menu::Controls||page==Menu::Audio||page==Menu::InGame;
    out.push(Menu::Pause,options?1:page==Menu::Confirm?4:2);
    if(page==Menu::Options||page==Menu::Extras||page==Menu::Confirm){out.push(page,menu.selected);return out;}
    const int parent=page==Menu::Graphics||page==Menu::Inventory?0:page==Menu::Controls||page==Menu::Credits?1:page==Menu::Audio||page==Menu::Attribution?2:3;
    out.push(options?Menu::Options:Menu::Extras,parent);
    out.push(page,menu.selected);
    return out;
}
// Return through the same hierarchy the renderer displays. Side effects
// (saving options or unpausing) remain with the controller.
inline bool pop(Menu& menu){
    const auto path=stack(menu);
    if(path.count<2)return false;
    const auto parent=path.layers[path.count-2];
    menu.go(parent.page);
    menu.selected=parent.selected;
    return true;
}
constexpr ui202::Panel childPanel(ui202::Panel parent,int row,int textWidth,int rows,int extraHeight=0){
    constexpr int margin=8,right=472,bottom=ui202::objective.y-5;
    const int w=std::clamp(textWidth+37,106,220);
    const int h=std::clamp(rows*ui202::rowStep+10+extraHeight,28,bottom-margin);
    // Cascade toward the left; a narrow screen may require overlap. Keep
    // the objective unobscured and anchor the child near the selected row.
    const int x=std::clamp(parent.x+6-w,margin,right-w);
    const int selectedY=ui202::rowY(parent,row);
    int y=std::clamp(selectedY-7,margin,bottom-h);
    // If a long translated label forces horizontal overlap, preserve the
    // parent selection row whenever a vertical adjustment can fit.
    if(x+w>parent.x+6){
        const int below=selectedY+ui202::rowStep;
        const int above=selectedY-3-h;
        if(below+h<=bottom)y=std::max(margin,below);
        else if(above>=margin)y=above;
    }
    return {x,y,w,h};
}
}
