#pragma once
#include "menu_layout.hpp"
#include "game_session.hpp"

namespace menu_details {
using Menu=experience13::Menu;
constexpr int height(Menu::Page page,int creditPage){
    switch(page){
    case Menu::Summary:return 110;
    case Menu::Inventory:return 142;
    case Menu::Attribution:return 98;
    case Menu::Credits:return creditPage==2?84:200;
    default:return 84;
    }
}
// Place compact details under their parent when possible. Taller detail
// pages are confined to the left of the root; never cover root or objective.
constexpr bool overlaps(ui202::Panel a,ui202::Panel b){
    return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;
}
constexpr ui202::Panel panel(bool paused,ui202::Panel root,ui202::Panel parent,Menu::Page page,int creditPage){
    const int h=height(page,creditPage);
    const int desired=page==Menu::Credits&&creditPage!=2?448:page==Menu::Inventory?340:270;
    if(!paused){const int w=desired;return {(480-w)/2,(237-h)/2,w,h};}
    const int w=std::min(desired,root.x-20);
    constexpr int bottom=ui202::objective.y-5;
    // Try below stats first, without assuming the parent fills the whole
    // width. If necessary try a narrower window entirely left of the parent.
    const int belowStats=ui202::pauseStats.y+ui202::pauseStats.h+4;
    const ui202::Panel first{8,belowStats,w,h};
    if(first.y+h<=bottom&&!overlaps(first,parent))return first;
    const int narrow=std::min(w,parent.x-12);
    const int minimum=page==Menu::Inventory?190:page==Menu::Credits&&creditPage!=2?240:180;
    if(narrow>=minimum&&belowStats+h<=bottom)return {8,belowStats,narrow,h};
    const int below=std::max(belowStats,parent.y+parent.h+4);
    if(below+h<=bottom)return {8,below,w,h};
    // Tall content is intentionally modal on the left, not over the root.
    return {8,std::min(belowStats,bottom-h),w,h};
}
constexpr int footerY(ui202::Panel p){return p.y+p.h-19;}
constexpr int creditY(ui202::Panel p,int i){return p.y+24+i*38;}
constexpr int statsY(ui202::Panel p,int row){return p.y+7+row*18;}
constexpr ui202::Panel rootPanel(int width){
    const int w=std::clamp(width+37,116,ui202::pauseActions.w);
    return {ui202::pauseActions.x+ui202::pauseActions.w-w,ui202::pauseActions.y,w,100};
}
}
