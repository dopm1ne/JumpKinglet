#pragma once

#include "psp_viewport.hpp"
#include "ui_layout.hpp"

namespace hud252 {
struct Gutter {
    int x,width;
    constexpr int center()const{return x+width/2;}
    constexpr int limit()const{return width-4;}
};
inline constexpr Gutter leftGutter{0,psp_viewport::screenLeft};
inline constexpr Gutter rightGutter{psp_viewport::screenLeft+psp_viewport::roomScreenWidth,
                                   480-psp_viewport::screenLeft-psp_viewport::roomScreenWidth};
inline constexpr int topY=4, bottomY=psp_viewport::screenHeight-16;
enum class GutterFace { Menu, Small, Bitmap };

// Check the actual glyph ink, including negative bearings, against the
// centered sidebar and the 16-pixel line slot. Never ellipsize a HUD number.
inline bool gutterFits(const ui20::Metrics& metrics,const char* value,Gutter gutter){
    char32_t glyphs[24]{};
    const auto n=ui20::decodeLabel(value,glyphs,24);
    const int width=ui20::width(metrics,glyphs,n);
    if(!n||width>gutter.limit())return false;
    const int origin=gutter.center()-width/2;
    int pen=0;
    for(unsigned i=0;i<n;++i){
        const auto& g=metrics[ui20::glyphIndex(glyphs[i])];
        pen+=i?g.left+g.spacing:std::max(0,int(g.left));
        if(g.w&&g.h&&(origin+pen+g.cx<gutter.x+2||
           origin+pen+g.cx+g.w>gutter.x+gutter.width-2||
           g.cy< -4||g.cy+g.h>12))return false;
        pen+=g.body+g.right;
    }
    return true;
}
inline bool bitmapFits(const char* value,Gutter gutter){
    return value&&*value&&std::strlen(value)*6<=static_cast<unsigned>(gutter.limit());
}
inline GutterFace gutterFace(const ui20::Data* fonts,Gutter gutter,const char* first,
                             const char* second=nullptr,bool preferSmall=false){
    if(fonts){
        const auto fits=[&](unsigned i){
            return gutterFits(fonts->metrics[i],first,gutter)&&
                (!second||gutterFits(fonts->metrics[i],second,gutter));
        };
        if(!preferSmall&&fits(0))return GutterFace::Menu;
        if(fits(1))return GutterFace::Small;
    }
    return GutterFace::Bitmap;
}
} // namespace hud252
