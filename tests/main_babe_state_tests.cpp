#include "dialogue.hpp"
#include "weather.hpp"
#include "profile_store.hpp"
#include "game_session.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #expr); std::exit(1); } } while (false)

static dialogue20::Data dialogue;
static weather20::Data weather;

template <class T> void load(const char* path, T& data) {
    auto* f = std::fopen(path, "rb");
    CHECK(f);
    CHECK(std::fread(&data, 1, sizeof(data), f) == sizeof(data));
    CHECK(std::fgetc(f) == EOF);
    CHECK(std::fclose(f) == 0);
}

int main(int argc, char** argv) {
    using namespace dialogue20;
    if (argc == 3) {
        load(argv[1], dialogue);
        load(argv[2], weather);
        CHECK(dialogue20::valid(dialogue));
        CHECK(weather20::valid(weather));
        CHECK(dialogue.lineCount == 319 && dialogue.quoteCount == 109);
        CHECK(dialogue.npcs[3].screen == 15 && dialogue.perches[13].screen == 32);
        CHECK(title(dialogue,2,false) && title(dialogue,2,true) && !title(dialogue,1,false));
        CHECK(weather.screens[8].sprites && !weather.effects[weather.screens[8].group].foreground);
        CHECK(weather.screens[22].sprites && weather.effects[weather.screens[22].group].foreground);
        unsigned masked = 0;
        for (const auto& screen : weather.screens) masked += screen.count > 1;
        CHECK(masked >= 3);
        return 0;
    }

    dialogue.tag = magic; dialogue.quoteCount = 7; dialogue.lineCount = 1;
    constexpr char text[] = "ONE\0TWO";
    dialogue.bytes = sizeof(text);
    std::memcpy(dialogue.pool, text, sizeof(text));
    dialogue.lines[0] = {{0, 4}};
    int i = 0;
    for (auto& n : dialogue.npcs) {
        n.screen = ++i; n.x = n.y = 20; n.w = n.h = 16;
        n.triggerX = n.triggerY = 10; n.triggerW = n.triggerH = 30;
        n.bubbleW = 160; n.delay = 2; n.reveal = 5;
        n.idleCount = 1; n.idle[0].ticks = 6;
        n.talkCount = 2; n.talk[0] = {0,0,12}; n.talk[1] = {16,0,24};
        n.firstQuote = 0; n.quoteCount = 3;
    }
    dialogue.npcs[3].firstQuote = 3; dialogue.npcs[3].quoteCount = 4;
    dialogue.quotes[0] = {Intro,0,0,1};
    dialogue.quotes[1] = {Screen,2,0,1};
    dialogue.quotes[2] = {Completed,0,0,1};
    dialogue.quotes[3] = {Sale,0,0,1};
    dialogue.quotes[4] = {NoGold,0,0,1};
    dialogue.quotes[5] = {Sell,0,0,1};
    dialogue.quotes[6] = {Sold,0,0,1};
    for (unsigned n = 0; n < ravenCount; ++n)
        dialogue.perches[n] = {uint16_t(5+n),100,100,uint16_t(n==12),0,0};
    for (unsigned n = 0; n < locationCount; ++n)
        dialogue.locations[n] = {uint16_t(2+n),{0,4}};
    CHECK(dialogue20::valid(dialogue));
    dialogue.lines[0].offset[1] = dialogue.bytes;
    CHECK(!dialogue20::valid(dialogue));
    dialogue.lines[0].offset[1] = 4;
    const auto* frames = dialogue.npcs[0].talk;
    CHECK(frameAt(frames, 2, 11).u == 0 && frameAt(frames, 2, 12).u == 16);
    CHECK(frameAt(frames, 2, 35).u == 16 && frameAt(frames, 2, 36).u == 0);

    session09::Stats stats;
    Conversation speech;
    auto tick = [&](unsigned screen) { speech.tick(dialogue,screen,10,10,16,24,stats.awards,19); };
    auto visit = [&](unsigned screen) { tick(43); tick(screen); tick(screen); tick(screen); };
    auto finish = [&] { CHECK(speech.advance(dialogue,1,stats.awards)); CHECK(speech.advance(dialogue,1,stats.awards)); };
    tick(1); tick(1); CHECK(speech.active < 0);
    tick(1); CHECK(speech.quote == 0 && speech.revealed(dialogue) == 0);
    CHECK(std::strcmp(speech.text(dialogue,0),"ONE")==0 && std::strcmp(speech.text(dialogue,1),"TWO")==0);
    tick(1);
    CHECK(speech.talkTick==1);
    CHECK(std::strcmp(title(dialogue,2,true),"TWO")==0 && !title(dialogue,1,false));
    finish(); CHECK(stats.awards & (1u<<8));
    visit(1); CHECK(speech.quote == 1);
    stats.awards |= completed; visit(1); CHECK(speech.quote == 2); finish();
    CHECK(stats.awards & (1u<<12));
    visit(4); CHECK(speech.quote == 3); finish();
    visit(4); CHECK(speech.quote == 4);
    CHECK(!tickRaven(dialogue,6,96,96,16,24,stats.awards));
    for (unsigned n = 0; n < ravenCount; ++n)
        CHECK(tickRaven(dialogue,5+n,96,96,16,24,stats.awards));
    const auto ring=ringRect(dialogue.perches[13]);
    CHECK(ring.x==91&&ring.y==104&&ring.w==8&&ring.h==4);
    CHECK(ringVisible(stats.awards)&&tickRing(dialogue,18,ring.x,ring.y,16,24,stats.awards)&&(stats.awards&goldRing));
    CHECK(!ringVisible(stats.awards)&&!tickRing(dialogue,18,ring.x,ring.y,16,24,stats.awards));
    uint32_t early=13u<<26;CHECK(ringVisible(early));
    CHECK(!tickRing(dialogue,18,ring.x-18,ring.y,18,26,early));
    CHECK(!tickRing(dialogue,17,ring.x,ring.y,18,26,early));
    CHECK(tickRing(dialogue,18,ring.x,ring.y,18,26,early)&&((early&ravenMask)>>26)==13);
    CHECK(tickRaven(dialogue,18,96,96,16,24,early)&&((early&ravenMask)>>26)==14);
    CHECK(!ringVisible(early)&&!ringVisible((13u<<26)|shoes)&&!ringVisible(12u<<26));
    visit(4); CHECK(speech.quote == 5); finish();
    CHECK((stats.awards & shoes) && !(stats.awards & goldRing));
    visit(4); CHECK(speech.quote == 6);

    const auto& world = platformer::demoWorld();
    platformer::Player player, spawn;
    session10::Store store;
    CHECK(!store.load(99,world,spawn,player,stats));
    stats.awards = completed | shoes | (ravenCount << 26);
    CHECK(store.save(world,player,stats));
    const auto expected = stats.awards;
    experience13::Practice practice;
    practice.enter(player,stats,spawn);
    stats.awards = 0;
    practice.leave(player,stats);
    CHECK(stats.awards == expected);
    CHECK(store.load(99,world,spawn,player,stats) && stats.awards == expected);
    char path[96];
    store.path(path,sizeof(path),store.slot);
    CHECK(std::remove(path)==0);

    weather.tag = weather20::magic;
    for (auto& effect : weather.effects) effect.fps = 12;
    weather.count = 1;
    weather.screens[8] = {0,0,1,4};
    weather.rects[0] = {119,119,121,121};
    CHECK(weather20::valid(weather));
    CHECK(weather20::frame(weather.effects[0],4) == 0 && weather20::frame(weather.effects[0],5) == 1);
    CHECK(weather20::frame(weather.effects[0],20) == 0);
    weather.screens[8].sprites = 3;
    CHECK(!weather20::valid(weather));
}
