#pragma once

#include "dialogue.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace ui20 {
enum class Progress : int { Off, Height, Screen };

constexpr int progress(Progress mode, int spawnY, int playerY, int rooms, int room) {
    if (mode == Progress::Off) return -1;
    if (mode == Progress::Screen)
        return rooms > 1 ? std::clamp(rooms - 1 - room, 0, rooms - 1) * 10000 / (rooms - 1) : 0;
    return spawnY > 0 ? int(std::clamp<int64_t>((int64_t(spawnY) - playerY) * 10000 / spawnY, 0, 10000)) : 0;
}

constexpr Progress adjusted(Progress mode, int delta) {
    return static_cast<Progress>((static_cast<int>(mode) + 3 + delta) % 3);
}

constexpr const char* translate(bool spanish, const char* english, const char* spanishText) {
    return spanish ? spanishText : english;
}

using Glyph = dialogue20::Glyph;
constexpr char32_t extras[] = U"ÁÉÍÓÚÜÑáéíóúüñ¡¿“”…ÖÄöäÅå";
constexpr char32_t dialogueExtras[] = U"¡¿Ááéíñóú“”…ü";
constexpr unsigned glyphCount = 95 + std::size(extras) - 1;
constexpr unsigned magic = 0x3132554a; // JU21
using Metrics = std::array<Glyph, glyphCount>;
struct Data {
    uint16_t menu[128 * 256], small[128 * 128], title[128 * 128], dialogue[128 * 128];
    uint32_t tag;
    Metrics metrics[4];
};
static_assert(sizeof(Data) == 173444);

inline bool valid(const Data& data) {
    if (data.tag != magic) return false;
    for (unsigned i = 0; i < 4; ++i)
        for (const auto& g : data.metrics[i])
            if (g.x < 0 || g.y < 0 || g.w < 0 || g.h < 0 || g.x + g.w > 128 ||
                g.y + g.h > (i == 0 ? 256 : 128) || g.cx < -32 || g.cx > 32 ||
                g.cy < -32 || g.cy > 32 || g.left < -16 || g.left > 16 ||
                g.right < -16 || g.right > 16 || g.body < 0 || g.body > 32 ||
                g.spacing < -8 || g.spacing > 8)
                return false;
    return true;
}

constexpr unsigned glyphIndex(char32_t c) {
    if (c >= 32 && c <= 126) return c - 32;
    for (unsigned i = 0; i + 1 < std::size(extras); ++i)
        if (c == extras[i]) return 95 + i;
    return '?' - 32;
}

constexpr char32_t uppercase(char32_t c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    switch (c) {
        case U'á': return U'Á'; case U'é': return U'É'; case U'í': return U'Í';
        case U'ó': return U'Ó'; case U'ú': return U'Ú'; case U'ü': return U'Ü';
        case U'ñ': return U'Ñ'; case U'ö': return U'Ö'; case U'ä': return U'Ä';
        case U'å': return U'Å'; default: return c;
    }
}

constexpr char asciiFallback(char32_t c) {
    switch (uppercase(c)) {
        case U'Á': case U'Ä': case U'Å': return 'A';
        case U'É': return 'E'; case U'Í': return 'I'; case U'Ó': case U'Ö': return 'O';
        case U'Ú': case U'Ü': return 'U'; case U'Ñ': return 'N';
        case U'¡': return '!'; case U'¿': return '?'; case U'…': return '.';
        case U'“': case U'”': return '"';
        default: return c >= 32 && c <= 126 ? char(uppercase(c)) : '?';
    }
}

inline char32_t utf8(const char*& p) {
    const unsigned c = static_cast<unsigned char>(*p++);
    if (c < 128) return c;
    const unsigned n = c >= 0xc2 && c <= 0xdf ? 1 : c >= 0xe0 && c <= 0xef ? 2 : c >= 0xf0 && c <= 0xf4 ? 3 : 0;
    if (!n) return '?';
    char32_t cp = c & (n == 1 ? 31u : n == 2 ? 15u : 7u);
    for (unsigned i = 0; i < n; ++i) {
        const unsigned next = static_cast<unsigned char>(*p);
        if ((next & 0xc0u) != 0x80u) return '?';
        ++p;
        cp = (cp << 6) | (next & 63u);
    }
    if ((n==2 && cp<0x800) || (n==3 && cp<0x10000) ||
        (cp>=0xd800 && cp<=0xdfff) || cp>0x10ffff) return '?';
    return cp;
}

// Bounded, allocation-free decoder for all menu labels. An omitted suffix
// is visible as an ellipsis rather than silently disappearing.
inline unsigned decodeLabel(const char* text,char32_t* out,unsigned capacity) {
    if(!text||!out||!capacity)return 0;
    unsigned n=0;
    while(*text&&n<capacity)out[n++]=utf8(text);
    if(*text)out[n-1]=U'…';
    return n;
}

constexpr char32_t fromDialogue(unsigned c) {
    return c < 127 ? char32_t(c) :
        c < 127 + std::size(dialogueExtras) - 1 ? dialogueExtras[c - 127] : U'?';
}

inline int width(const Metrics& metrics, const char32_t* text, unsigned count) {
    int end = 0, pen = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto& g = metrics[glyphIndex(text[i])];
        pen += (i ? g.left + g.spacing : std::max(0, int(g.left)));
        end = std::max({end, pen + g.body + std::max(0, int(g.right)), pen + g.cx + g.w});
        pen += g.body + g.right;
    }
    return end;
}

// Actual ink bounds, independent of advances and alignment. Use for small
// fixed viewports and mixed-font credit runs without changing ordinary labels.
struct Ink {int left=0,top=0,right=0,bottom=0;bool visible=false;};
inline Ink ink(const Metrics& metrics,const char32_t* text,unsigned count){
    Ink result;int pen=0;
    for(unsigned i=0;i<count;++i){
        const auto& g=metrics[glyphIndex(text[i])];
        pen+=i?g.left+g.spacing:std::max(0,int(g.left));
        if(text[i]!=U' '&&g.w&&g.h){
            const int l=pen+g.cx,t=g.cy,r=l+g.w,b=t+g.h;
            if(!result.visible)result={l,t,r,b,true};
            else {result.left=std::min(result.left,l);result.top=std::min(result.top,t);result.right=std::max(result.right,r);result.bottom=std::max(result.bottom,b);}
        }
        pen+=g.body+g.right;
    }
    return result;
}
constexpr int scaled(int value,unsigned q8){return value*int(q8)/256;}
inline unsigned fit(const Metrics& metrics, char32_t* text, unsigned count, int limit) {
    if (!text||!count||limit<=0) return 0;
    // Evaluate each ellipsis candidate against the unchanged prefix in one
    // pass. Keep the largest fitting prefix even with negative bearings.
    int pen=0,end=0;
    unsigned best=0;
    const auto& ellipsis=metrics[glyphIndex(U'…')];
    for(unsigned i=0;i<count;++i){
        const int ep=pen+(i?ellipsis.left+ellipsis.spacing:std::max(0,int(ellipsis.left)));
        const int ee=std::max({end,ep+ellipsis.body+std::max(0,int(ellipsis.right)),ep+ellipsis.cx+ellipsis.w});
        if(ee<=limit)best=i+1;
        const auto& g=metrics[glyphIndex(text[i])];
        pen+=i?g.left+g.spacing:std::max(0,int(g.left));
        end=std::max({end,pen+g.body+std::max(0,int(g.right)),pen+g.cx+g.w});
        pen+=g.body+g.right;
    }
    if(end<=limit)return count;
    if(best)text[best-1]=U'…';
    return best;
}

// Line boundaries and reveal counts refer to the complete line, so the block stays
// stationary while partially revealed. The source API uses twelve-pixel leading.
constexpr unsigned pageCapacity = 160, maxRows = 16;
constexpr Metrics fallbackMetrics() {
    Metrics metrics{};
    for (auto& g : metrics) { g.body=6; g.w=5; }
    return metrics;
}
inline constexpr auto bitmapMetrics=fallbackMetrics();
constexpr int dialogueLeading = 12;
struct Placement { int anchor, y; bool extendsRight; };
constexpr Placement dialoguePlacement(int sceneLeft, int sceneWidth, int x, int y,
                                        int width, unsigned rows, bool right, bool above) {
    constexpr int margin = 8, bottom = 232;
    const int minX = sceneLeft + margin, maxX = sceneLeft + sceneWidth - margin;
    const int height = int(rows) * dialogueLeading;
    const int block = std::clamp(width, 0, maxX-minX);
    if (right && x+block>maxX && x-block>=minX) right=false;
    if (!right && x-block<minX && x+block<=maxX) right=true;
    x = std::clamp(x, minX + (right?0:block), maxX - (right?block:0));
    y = std::clamp(y - (above ? height : 0), 16, std::max(16,bottom-height));
    return {x, y, right};
}
struct Row { unsigned start, end; int width; };
struct Bubble { std::array<Row,maxRows> rows{}; unsigned count = 0; };
inline Bubble wrap(const Metrics& metrics, const char32_t* text, unsigned length, int limit) {
    Bubble out;
    for (unsigned first = 0; first < length && out.count < maxRows;) {
        unsigned end = first, space = first;
        while (end < length && width(metrics, text+first, end-first+1) <= limit) {
            if (text[end] == ' ') space = end;
            ++end;
        }
        if (end < length && space > first) end = space;
        if (end == first) ++end;
        out.rows[out.count++] = {first,end,width(metrics,text+first,end-first)};
        first = end;
        while (first < length && text[first]==' ') ++first;
    }
    return out;
}
}
