#pragma once
#include "pause_layers.hpp"

namespace menu_navigation {
using M=experience13::Menu;
enum class BackAction { None, Resume, Title };
// Pure route changes; caller owns persistence and gameplay side effects.
inline BackAction back(M& menu){
    if(menu.pauseBackdrop()&&menu.page!=M::Pause){
        if(menu.page==M::Confirm)menu.quitConfirm278=false;
        if(pause_ui::pop(menu))return BackAction::None;
    }
    auto go=[&](M::Page page,int selected){menu.go(page);menu.selected=selected;};
    switch(menu.page){
    case M::Slots:go(M::Main,0);break;
    case M::Controls:go(M::Options,1);break;
    case M::Graphics:go(M::Options,0);break;
    case M::Audio:go(M::Options,2);break;
    case M::InGame:go(M::Options,3);break;
    case M::Options:go(menu.back,menu.back==M::Pause?1:3);break;
    case M::Extras:go(menu.extrasBack,2);break;
    case M::Inventory:go(M::Extras,0);break;
    case M::Credits:go(M::Extras,1);break;
    case M::Attribution:go(M::Extras,2);break;
    case M::Summary:go(M::Extras,3);break;
    case M::Confirm:{const bool quit=menu.quitConfirm278;menu.quitConfirm278=false;go(menu.confirmBack,menu.confirmBack==M::Pause?4:quit?4:1);break;}
    case M::Pause:return BackAction::Resume;
    case M::Main:return BackAction::Title;
    default:break;
    }
    return BackAction::None;
}
}
