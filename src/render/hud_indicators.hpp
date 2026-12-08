#pragma once

#include "hud_gutters.hpp"
#include <array>
#include <cstdio>
#include <limits>

namespace hud252 {
enum class Indicator { Progress, Fps, Battery };
inline constexpr unsigned indicatorRgb=0x00eeeeee, lowBatteryRgb=0x008888ff;
inline constexpr int indicatorHeight=12, indicatorMargin=5;
inline constexpr int indicatorBottom=psp_viewport::screenHeight-indicatorMargin-indicatorHeight;

inline void indicatorText(char (&out)[12], Indicator kind, int value) {
    switch(kind) {
    case Indicator::Progress: {
        const int tenth=std::clamp(value,0,10000)/10;
        std::snprintf(out,sizeof(out),"%d.%d%%",tenth/10,tenth%10);
        break;
    }
    case Indicator::Fps:
        if(value<=0) std::snprintf(out,sizeof(out),"-- FPS");
        else if(value>=995) std::snprintf(out,sizeof(out),"99+ FPS");
        else std::snprintf(out,sizeof(out),"%d FPS",std::max(1,(value+5)/10));
        break;
    case Indicator::Battery:
        std::snprintf(out,sizeof(out),"%d%%",std::clamp(value,0,100));
        break;
    }
}

struct IndicatorStyle {
    unsigned face=0, scale=256;
    int digit=0, top=0, height=0;
    bool valid=false;
};
inline int indicatorGlyphWidth(const ui20::Metrics& metrics,char c,unsigned scale) {
    return c==' '?3:std::max(1,ui20::scaled(metrics[ui20::glyphIndex(c)].w,scale));
}
inline bool digitCharacter(char c){return c>='0'&&c<='9';}
inline int indicatorWidth(const ui20::Metrics& metrics,const IndicatorStyle& style,const char* text) {
    int width=0;
    for(;*text;++text)width+=(digitCharacter(*text)?style.digit:indicatorGlyphWidth(metrics,*text,style.scale))+1;
    return std::max(0,width-1);
}
inline IndicatorStyle indicatorStyle(const ui20::Data* fonts) {
    IndicatorStyle best{};
    if(!fonts)return best;
    const int available=std::min(leftGutter.width,rightGutter.width)-2*indicatorMargin;
    for(unsigned face=0;face<2;++face){
        const auto& metrics=fonts->metrics[face];
        for(unsigned scale=256;scale>=64;--scale){
            IndicatorStyle candidate{face,scale,0,0,0,true};
            int top=1000,bottom=-1000;
            for(const char c: "0123456789.%+-FPS"){
                if(!c)continue;
                const auto& g=metrics[ui20::glyphIndex(c)];
                const int h=ui20::scaled(g.cy+g.h,scale)-ui20::scaled(g.cy,scale);
                if(!g.w||h<=0){candidate.valid=false;break;}
                if(digitCharacter(c))candidate.digit=std::max(candidate.digit,indicatorGlyphWidth(metrics,c,scale));
                top=std::min(top,ui20::scaled(g.cy,scale));
                bottom=std::max(bottom,ui20::scaled(g.cy+g.h,scale));
            }
            if(!candidate.valid)break;
            candidate.top=top;candidate.height=bottom-top;
            if(candidate.height>indicatorHeight ||
               indicatorWidth(metrics,candidate,"99+ FPS")>available ||
               indicatorWidth(metrics,candidate,"-- FPS")>available ||
               indicatorWidth(metrics,candidate,"100.0%")>available ||
               indicatorWidth(metrics,candidate,"100%")>available)continue;
            if(!best.valid||candidate.height>best.height)best=candidate;
            break;
        }
    }
    return best;
}
struct IndicatorQuad { int u,v,u2,v2,x,y,x2,y2; };
struct IndicatorGeometry {
    std::array<IndicatorQuad,8> quads{};
    unsigned count=0;
};
inline IndicatorGeometry indicatorGeometry(const ui20::Metrics& metrics,const IndicatorStyle& style,
                                            const char* text,Gutter gutter,int y) {
    IndicatorGeometry out;
    const int width=indicatorWidth(metrics,style,text);
    int pen=gutter.center()-width/2;
    const int baseline=y+(indicatorHeight-style.height)/2-style.top;
    for(;*text;++text){
        const char c=*text;
        const auto& g=metrics[ui20::glyphIndex(c)];
        const int w=indicatorGlyphWidth(metrics,c,style.scale);
        const int cell=digitCharacter(c)?style.digit:w;
        if(c!=' '&&g.w&&g.h&&out.count<out.quads.size()){
            const int x=pen+(cell-w)/2;
            out.quads[out.count++]={g.x,g.y,g.x+g.w,g.y+g.h,x,
                baseline+ui20::scaled(g.cy,style.scale),x+w,
                baseline+ui20::scaled(g.cy+g.h,style.scale)};
        }
        pen+=cell+1;
    }
    return out;
}
struct IndicatorCache {
    int value=std::numeric_limits<int>::min();
    char text[12]{};
    IndicatorGeometry geometry{};
    bool update(Indicator kind,int next,const ui20::Data* fonts,const IndicatorStyle& style) {
        // Quantize to what the player actually sees; sub-display changes
        // never trigger string formatting or geometry generation.
        if(kind==Indicator::Progress)next=(std::clamp(next,0,10000)/10)*10;
        else if(kind==Indicator::Fps)next=next<=0?0:next>=995?995:std::max(1,(next+5)/10)*10;
        else next=std::clamp(next,0,100);
        if(value==next)return false;
        value=next;indicatorText(text,kind,next);
        if(fonts&&style.valid)
            geometry=indicatorGeometry(fonts->metrics[style.face],style,text,
                kind==Indicator::Fps?leftGutter:rightGutter,
                kind==Indicator::Progress?indicatorMargin:indicatorBottom);
        return true;
    }
};
} // namespace hud252
