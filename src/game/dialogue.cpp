#include "dialogue.hpp"

#include <cstring>

namespace dialogue20 {
bool valid(const Data& data) {
    if (data.tag != magic || !data.quoteCount || data.quoteCount > maxQuotes ||
        !data.lineCount || data.lineCount > maxLines || !data.bytes ||
        data.bytes > poolSize || data.reserved || data.ravenU + 72u > atlasSize ||
        data.ravenV + 32u > atlasSize)
        return false;
    for (unsigned i = 0; i < ravenCount; ++i) {
        const auto& p = data.perches[i];
        if (p.screen < 1 || p.screen > 43 || (i && p.screen <= data.perches[i-1].screen) ||
            p.x >= 480 || p.y >= 360 || p.treasure > 1 || p.lookLeft > 1 || p.flyLeft > 1)
            return false;
    }
    if (!data.perches[ravenCount-2].treasure || data.perches[ravenCount-1].treasure)
        return false;
    for (unsigned i = 0; i < npcCount; ++i) {
        const auto& n = data.npcs[i];
        if (n.screen < 1 || n.screen > 43 || n.x >= 480 || n.y >= 360 ||
            !n.w || !n.h || !n.triggerW || !n.triggerH || n.bubbleW < 80 || n.bubbleW > 200 ||
            n.anchor > 7 || n.delay > 600 || !n.reveal || n.reveal > 60 ||
            !n.idleCount || n.idleCount > 8 || !n.talkCount || n.talkCount > 8 ||
            !n.quoteCount || n.firstQuote + n.quoteCount > data.quoteCount)
            return false;
        for (auto clip : {n.idle, n.talk}) {
            const unsigned count = clip == n.idle ? n.idleCount : n.talkCount;
            for (unsigned f = 0; f < count; ++f)
                if (!clip[f].ticks || clip[f].u + n.w > atlasSize || clip[f].v + n.h > atlasSize)
                    return false;
        }
    }
    for (const auto& g : data.glyphs)
        if (g.x < 0 || g.y < 0 || g.w < 0 || g.h < 0 || g.x + g.w > int(fontSize) ||
            g.y + g.h > int(fontSize) || g.cx < -32 || g.cx > 32 || g.cy < -32 || g.cy > 32 ||
            g.left < -16 || g.left > 16 || g.right < -16 || g.right > 16 ||
            g.body < 0 || g.body > 32 || g.spacing < -8 || g.spacing > 8)
            return false;
    for (unsigned i = 0; i < data.quoteCount; ++i) {
        const auto& q = data.quotes[i];
        if (q.kind > NoGold || q.screen > 43 || !q.count || q.firstLine + q.count > data.lineCount)
            return false;
    }
    const auto validText = [&](unsigned start, unsigned maxRows) {
            if (start >= data.bytes) return false;
            unsigned size = 0, rows = 1;
            for (unsigned stop = start; ; ++stop) {
                if (stop >= data.bytes || size > 160 || rows > maxRows) return false;
                const auto c = static_cast<unsigned char>(data.pool[stop]);
                if (!c) break;
                if (c == '\n') ++rows;
                else if (c < 32 || c >= 32 + glyphCount) return false;
                ++size;
            }
            return size != 0;
    };
    for (unsigned i = 0; i < data.lineCount; ++i)
        for (unsigned start : data.lines[i].offset)
            if (!validText(start,12)) return false;
    for (unsigned i = 0; i < locationCount; ++i) {
        const auto& location = data.locations[i];
        if (!location.screen || location.screen > 43 ||
            (i && location.screen <= data.locations[i-1].screen)) return false;
        for (unsigned start : location.offset)
            if (!validText(start,1)) return false;
    }
    for (const auto& s : data.soles)
        if ((s.w == 0) != (s.h == 0) || s.x+s.w > 48 || s.y+s.h > 48 ||
            s.u+s.w > 256 || s.v+s.h > 64)
            return false;
    return true;
}

const char* title(const Data& data, unsigned screen, bool spanish) {
    for (const auto& location : data.locations)
        if (location.screen == screen)
            return data.pool + location.offset[spanish];
    return nullptr;
}

bool touches(const Npc& n, unsigned screen, int x, int y, int w, int h) {
    return n.screen == screen && x < n.triggerX + n.triggerW && n.triggerX < x + w &&
           y < n.triggerY + n.triggerH && n.triggerY < y + h;
}

const Frame& frameAt(const Frame* frames, unsigned count, uint32_t ticks) {
    static constexpr Frame empty{0, 0, 1};
    // The on-disk NPC format permits at most eight frames per clip.
    if (!frames || count == 0 || count > 8)
        return empty;
    unsigned length = 0;
    for (unsigned i = 0; i < count; ++i)
        length += frames[i].ticks;
    if (length == 0)
        return empty;
    ticks %= length;
    for (unsigned i = 0; i < count; ++i) {
        if (ticks < frames[i].ticks)
            return frames[i];
        ticks -= frames[i].ticks;
    }
    return empty;
}

bool tickRing(const Data& data,unsigned screen,int x,int y,int w,int h,uint32_t& flags){
    if(!ringVisible(flags))return false;
    const auto r=ringRect(data.perches[ravenCount-1]);
    if(int(screen)!=r.screen||x>=r.x+r.w||r.x>=x+w||y>=r.y+r.h||r.y>=y+h)return false;
    flags|=goldRing;return true;
}
bool tickRaven(const Data& data, unsigned screen, int x, int y, int w, int h, uint32_t& flags) {
    const unsigned stage = (flags & ravenMask) >> 26;
    if (stage >= ravenCount || (stage<ravenCount-1&&(flags & (goldRing | shoes)))) return false;
    const auto& p = data.perches[stage];
    // Existing flee predicate retained until IsPlayerClose is recovered.
    if (p.screen != screen || x >= int(p.x)+16 || int(p.x)-16 >= x+w ||
        y >= p.y || int(p.y)-32 >= y+h)return false;
    flags = (flags & ~ravenMask) | ((stage + 1) << 26);
    return true;
}

static uint32_t heard(unsigned npc, bool completion) {
    return 1u << ((completion ? 12 : 8) + npc);
}

static int choose(const Data& data, int index, Kind kind, unsigned progress,
                  uint32_t seed, int previous) {
    const auto& npc = data.npcs[index];
    int choices[maxQuotes];
    int size = 0;
    unsigned best = 0;
    for (unsigned i = npc.firstQuote; i < npc.firstQuote + npc.quoteCount; ++i) {
        const auto& q = data.quotes[i];
        if (q.kind != kind || q.screen > progress || q.screen < best) continue;
        if (q.screen > best) { size = 0; best = q.screen; }
        choices[size++] = int(i);
    }
    if (!size) return -1;
    seed ^= seed >> 16;
    seed *= 0x7feb352du;
    seed ^= seed >> 15;
    unsigned slot = seed % unsigned(size);
    if (size > 1 && choices[slot] == previous) slot = (slot + 1) % unsigned(size);
    return choices[slot];
}

void Conversation::tick(const Data& data, unsigned screen, int x, int y, int w, int h,
                        uint32_t& flags, uint32_t seed,unsigned language) {
    const unsigned progress = std::max(unsigned((flags & progressMask) >> 16), std::min(screen, 43u));
    flags = (flags & ~progressMask) | (progress << 16);
    int inside = -1;
    for (unsigned i = 0; i < npcCount; ++i)
        if (touches(data.npcs[i], screen, x, y, w, h)) { inside = int(i); break; }
    if (inside != pending) {
        pending = inside;
        waited = 0;
        latched = active = quote = -1;
    }
    if (active >= 0) {
        if (age < 65535) ++age;
        ++talkTick;
        // Original SayLine reveals characters on a timer, then pauses 2.2s.
        // Keep the existing interaction gate and optional manual skip.
        const auto* line=text(data,language);
        const unsigned revealTicks=unsigned(std::strlen(line))*data.npcs[active].reveal;
        if(age>=revealTicks+lineHold275)advance(data,language,flags);
        return;
    }
    if (inside < 0 || inside == latched || waited++ < data.npcs[inside].delay) return;
    latched = inside;
    auto find = [&](Kind kind) { return choose(data, inside, kind, progress, seed, previousQuote); };
    if ((flags & completed) && !(flags & heard(inside, true))) quote = find(Completed);
    if (quote < 0 && !(flags & heard(inside, false))) quote = find(Intro);
    if (quote < 0 && inside == 3) {
        if (flags & shoes) quote = find(Sold);
        else if (!(flags & heardSale)) quote = find(Sale);
        else if (flags & goldRing) quote = find(Sell);
        else quote = find(NoGold);
    }
    if (quote < 0) quote = find(Screen);
    if (quote >= 0) { active = inside; previousQuote = quote; age = page = 0; talkTick = 0; }
}

const char* Conversation::text(const Data& data, unsigned language) const {
    return active < 0 ? nullptr : data.pool + data.lines[data.quotes[quote].firstLine + page].offset[language];
}

unsigned Conversation::revealed(const Data& data) const {
    return active < 0 ? 0 : age / data.npcs[active].reveal;
}

bool Conversation::advance(const Data& data, unsigned language, uint32_t& flags) {
    const char* line = text(data, language);
    if (!line) return false;
    if (revealed(data) < std::strlen(line)) {
        age = unsigned(std::strlen(line)) * data.npcs[active].reveal;
        return true;
    }
    const auto& selected = data.quotes[quote];
    if (++page < selected.count) { age = 0; return true; }
    if (selected.kind == Intro) flags |= heard(active, false);
    if (selected.kind == Completed) flags |= heard(active, true);
    if (selected.kind == Sale) flags |= heardSale;
    if (selected.kind == Sell && (flags & goldRing) && !(flags & shoes))
        flags = (flags & ~goldRing) | shoes;
    active = quote = -1;
    return true;
}
}
