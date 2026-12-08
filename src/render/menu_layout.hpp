#pragma once
#include <algorithm>
#include "author_credit.hpp"
#include "hud.hpp"
namespace ui202 {
struct Panel { int x,y,w,h; };
constexpr int rowStep=18, rowOffset=7;
constexpr Panel mainPanel{16,122,184,124};
constexpr Panel mainCredit{16,17,272,18};
constexpr int originalFooterY=250;
constexpr int originalCreditRight=464,originalCreditWidth=160;
constexpr int nativeFooterCenter=240,nativeFooterWidth=346,nativeFooterY=251;
constexpr int nativeWidth(int logical){return logical*272/360;}
constexpr int logicalWidth(int native){return (native*360+271)/272;}
static_assert(mainCredit.x+mainCredit.w<originalCreditRight-originalCreditWidth&&nativeFooterCenter-nativeFooterWidth/2>=59&&nativeFooterCenter+nativeFooterWidth/2<=421);

constexpr const char* originalCredit="(C) 2020 Nexile";
constexpr unsigned headerCreditRgb=0xaaaaaa;
// Match the original copyright: hidden until the front menu replaces the title.
constexpr bool headerCreditsVisible(bool title){return !title;}
constexpr unsigned creditPages=3;
// Measured in the PC 480x360 client image (277 reference, frame 40/60/85/90).
namespace pc278 {
constexpr int scale(int p){return p*272/360;}
constexpr int x(int p){return 59+scale(p);}
constexpr Panel project(Panel p){return {x(p.x),scale(p.y),scale(p.x+p.w)-scale(p.x),scale(p.y+p.h)-scale(p.y)};}
constexpr Panel root{17,177,120,146},stats{219,177,244,146};
constexpr int rowsY=177,firstTextY=191,rowStep=25,indent=14,selectedOffset=5;
constexpr int childX=77,detailX=137,creditY=36,authorX=44,authorWidth=278,copyrightRight=435,copyrightWidth=106;
constexpr int footerRight=462,footerY=333,promptY=220;
constexpr int boxHeight(int rows){return 21+rows*rowStep;}
static_assert(x(0)==59&&x(480)==421&&scale(360)==272);
static_assert(root.x+root.w<stats.x&&childX<root.x+root.w&&detailX>childX);
static_assert(authorX+authorWidth<copyrightRight-copyrightWidth&&creditY<50);
}

constexpr Panel childPanel{208,122,256,130};
constexpr Panel pauseStats{12,16,218,86};
constexpr Panel pauseActions{266,16,202,132};
constexpr Panel objective{24,237,432,25};
constexpr Panel largePanel{16,12,448,224};
constexpr bool inside(Panel p){return p.x>=0&&p.y>=0&&p.w>0&&p.h>0&&p.x+p.w<=480&&p.y+p.h<=272;}
// Stable root and child anchors across every menu depth. Only the child height changes.
constexpr Panel rootPanel(bool paused){return paused?pauseActions:mainPanel;}
constexpr Panel detailPanel(bool paused){return paused?Panel{12,16,240,194}:childPanel;}
constexpr int stepFor(Panel /*p*/){return rowStep;}
constexpr Panel fixedRows(Panel p,int rows){return {p.x,p.y,p.w,std::min(p.h,rows*stepFor(p)+10)};}
constexpr int rowY(Panel p,int row){return p.y+rowOffset+row*stepFor(p);}
static_assert(mainPanel.y+mainPanel.h<originalFooterY&&mainCredit.y+mainCredit.h<mainPanel.y&&mainCredit.x+mainCredit.w<=originalCreditRight-originalCreditWidth);
constexpr int textOffset(unsigned /*tick*/){return 5;}
constexpr int pauseContentAt=9, pauseStatsAt=pauseContentAt,pauseObjectiveAt=pauseContentAt;
constexpr Panel compact(Panel p,int widest,int rows,bool right){
 const int width=std::clamp(widest+36,48,p.w),height=std::min(p.h,rows*rowStep+4);
 return {right?p.x+p.w-width:p.x,p.y,width,height};
}
struct ShoulderMotion {bool left,right;};
constexpr ShoulderMotion shoulderMotion(bool left,bool right,bool l,bool r,bool leftShortcut){
 return {left||(l&&!r&&!leftShortcut),right||(r&&!l)};
}
// Both shoulders are reserved for diagnostics only after a deliberate hold.
struct CaptureChord {
 unsigned age=0;bool fired=false;
 bool tick(bool both,unsigned ticks){if(!both){age=0;fired=false;return false;}age=std::min(30u,age+std::min(4u,ticks));if(age==30&&!fired){fired=true;return true;}return false;}
};
// 2-second cycle: hold, fade out, hidden, fade in. 60 Hz logical ticks.
constexpr unsigned titlePromptPeriod=120;
constexpr unsigned titlePromptAlpha(unsigned ticks){
 const unsigned t=ticks%titlePromptPeriod;
 return t<48?255:t<72?(72-t)*255/24:t<96?0:(t-96)*255/24;
}
// Original IntroState: opening wait, text (1/3/1 s), reveal, end pause.
constexpr unsigned introTextStart=60,introTextEnd=360,introRevealEnd=420,introTicks=540;
constexpr unsigned introAlpha(unsigned t){
 if(t<introTextStart||t>=introTextEnd)return 0;
 const unsigned age=t-introTextStart;
 return age<60?hud252::fadeIn(age,60):age<240?255:hud252::fadeOut(age-240,60);
}
constexpr unsigned introBlack(unsigned t){return t<introTextEnd?255:hud252::fadeOut(t-introTextEnd,60);}
constexpr unsigned skipIntro(unsigned t){return t<introTextEnd?introTextEnd:t;}
constexpr int titleLine(int textWidth,int sceneWidth){return std::clamp((sceneWidth-textWidth-28)/2,0,24);}
}
