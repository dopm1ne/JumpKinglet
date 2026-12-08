#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace dialogue20 {
constexpr unsigned npcCount = 4, maxQuotes = 128, maxLines = 384, poolSize = 49152;
constexpr unsigned atlasSize = 256, fontSize = 128, glyphCount = 108, locationCount = 10;
constexpr uint32_t magic = 0x3032444a; // JD20
enum Kind : uint16_t { Intro, Completed, Screen, Sale, Sell, Sold, NoGold };
// The dialogue bits share the existing 32-bit awards field, whose low bits are
// used by 0.19. Practice already snapshots the complete Stats value.
constexpr uint32_t completed = 1u << 22, goldRing = 1u << 23, shoes = 1u << 24;
constexpr uint32_t heardSale = 1u << 25;
constexpr uint32_t progressMask = 63u << 16;
constexpr uint32_t ravenMask = 15u << 26;
constexpr unsigned ravenCount = 14;
constexpr unsigned lineHold275=132; // PC SayLine completion followed by 2.2 seconds.

struct Glyph { int16_t x, y, w, h, cx, cy, left, body, right, spacing; };
struct Frame { uint16_t u, v, ticks; };
struct Npc {
    uint16_t screen, x, y, w, h;
    int16_t triggerX, triggerY;
    uint16_t triggerW, triggerH, bubbleW, anchor, delay, reveal;
    uint16_t idleCount, talkCount, firstQuote, quoteCount;
    Frame idle[8], talk[8];
};
struct Quote { uint16_t kind, screen, firstLine, count; };
struct Line { uint16_t offset[2]; };
struct Perch { uint16_t screen, x, y, treasure, lookLeft, flyLeft; };
struct Location { uint16_t screen, offset[2]; };
struct Overlay { uint16_t u, v, w, h, x, y; };
struct Data {
    uint16_t atlas[atlasSize * atlasSize], font[fontSize * fontSize];
    uint32_t tag;
    uint16_t quoteCount, lineCount, bytes, reserved;
    Npc npcs[npcCount];
    uint16_t ravenU, ravenV;
    Perch perches[ravenCount];
    Location locations[locationCount];
    Glyph glyphs[glyphCount];
    Quote quotes[maxQuotes];
    Line lines[maxLines];
    char pool[poolSize];
    uint8_t texturePadding[20];
    uint16_t boots[256 * 64];
    Overlay soles[16]; // Atlas cells 19–34. Decorative cells have empty overlays.
};
static_assert(sizeof(Npc) == 130 && sizeof(Data) == 251456 && offsetof(Data, boots) % 64 == 0);

bool valid(const Data& data);
bool touches(const Npc& npc, unsigned screen, int x, int y, int w, int h);
// NPC clip (1–8 frames); empty or invalid clips return a stable fallback.
const Frame& frameAt(const Frame* frames, unsigned count, uint32_t ticks);
// PC RavenComp spawns the item at the last home; the item and bird are independent.
struct RingRect {int screen,x,y,w,h;};
constexpr RingRect ringRect(const Perch& p){return {p.screen,int(p.x)-9,int(p.y)+4,8,4};}
constexpr bool ringVisible(uint32_t flags){const unsigned stage=(flags&ravenMask)>>26;return stage>=ravenCount-1&&stage<=ravenCount&&!(flags&(goldRing|shoes));}
bool tickRing(const Data& data,unsigned screen,int x,int y,int w,int h,uint32_t& flags);
bool tickRaven(const Data& data, unsigned screen, int x, int y, int w, int h, uint32_t& flags);
const char* title(const Data& data, unsigned screen, bool spanish);

struct Conversation {
    int active = -1, quote = -1, latched = -1, pending = -1;
    unsigned page = 0, age = 0, waited = 0;
    uint32_t talkTick = 0;
    int previousQuote = -1;
    // Called once per physics tick. Advancing pages is a UI action.
    void tick(const Data& data, unsigned screen, int x, int y, int w, int h,
              uint32_t& flags, uint32_t seed,unsigned language=0);
    bool advance(const Data& data, unsigned language, uint32_t& flags);
    const char* text(const Data& data, unsigned language) const;
    unsigned revealed(const Data& data) const;
};
}
