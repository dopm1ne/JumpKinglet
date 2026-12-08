#include "ui_layout.hpp"
#include "settings.hpp"
#include "control_profile.hpp"
#include <cstdio>
#include <cstdlib>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"%d: %s\n",__LINE__,#x); std::exit(1); } } while (false)

static ui20::Data art;
static dialogue20::Data content;

int main(int argc, char** argv) {
    using namespace ui20;
    {
        const dialogue20::Frame clip[]={{10,20,2},{30,40,3},{50,60,0}};
        CHECK(&dialogue20::frameAt(clip,3,0)==&clip[0]);
        CHECK(&dialogue20::frameAt(clip,3,1)==&clip[0]);
        CHECK(&dialogue20::frameAt(clip,3,2)==&clip[1]);
        CHECK(&dialogue20::frameAt(clip,3,4)==&clip[1]);
        CHECK(&dialogue20::frameAt(clip,3,5)==&clip[0]);
        const dialogue20::Frame zero[]={{1,2,0},{3,4,0}};
        CHECK(dialogue20::frameAt(zero,2,12).ticks==1);
        CHECK(dialogue20::frameAt(nullptr,0,12).ticks==1);
        CHECK(dialogue20::frameAt(clip,0,12).ticks==1);
        CHECK(dialogue20::frameAt(clip,9,12).ticks==1);
    }
    CHECK(!std::strcmp(translate(false, "Options", "Opciones"),"Options"));
    CHECK(!std::strcmp(translate(true, "Options", "Opciones"),"Opciones"));
    const char* text="¿Español?";
    CHECK(utf8(text)==U'¿' && utf8(text)==U'E');
    while (*text && *text!='\xc3') ++text;
    CHECK(utf8(text)==U'ñ' && glyphIndex(U'ñ')!=glyphIndex(U'n'));
    CHECK(uppercase(U'ü')==U'Ü');

    CHECK(game_settings::Config{}.progress==Progress::Off);
    CHECK(progress(Progress::Off,100000,55555,43,10)==-1);
    CHECK(progress(Progress::Height,100000,55555,43,10)==4444);
    CHECK(progress(Progress::Height,100000,55545,43,10)==4445);
    CHECK(progress(Progress::Height,100000,110000,43,42)==0);
    CHECK(progress(Progress::Height,100000,-1,43,0)==10000);
    CHECK(progress(Progress::Screen,100000,80000,43,41)==238);
    CHECK(progress(Progress::Screen,100000,70000,43,41)==238);
    CHECK(progress(Progress::Screen,100000,70000,1,0)==0);
    CHECK(adjusted(Progress::Off,1)==Progress::Height && adjusted(Progress::Off,-1)==Progress::Screen);

    game_settings::Store::Rec old{0x34434b4a,7,72,61,1,0,0,1,2,3,17,0};
    old[11]=game_settings::Store::checksum(old);
    CHECK(safe14::writeRecord("jk20-options-a.cfg",old));
    game_settings::Store options;
    game_settings::Config cfg;
    CHECK(options.load(cfg)&&cfg.profile==2&&cfg.spanish&&cfg.parallax&&cfg.progress==Progress::Off);
    cfg.progress=Progress::Screen;
    CHECK(options.save(cfg));
    game_settings::Store current;
    CHECK(current.load(cfg)&&cfg.progress==Progress::Screen&&cfg.spanish);
    game_settings::Store::Rec preserved;
    CHECK(safe14::readRecord("jk20-options-a.cfg",preserved)==safe14::Valid&&preserved==old);
    char path[32];current.path(path,current.slot);
    CHECK(std::remove(path)==0&&std::remove("jk20-options-a.cfg")==0);

    controls11::LocationIntro title;
    title.tick(2,false); CHECK(!title.text());
    title.tick(2,true); CHECK(title.textAt(2)&&!title.textAt(3)&&title.opacity()==4);
    for (int i=1; i<60; ++i) title.tick(2,true);
    CHECK(title.opacity()==255);
    for (int i=60; i<240; ++i) title.tick(2,true);
    CHECK(title.opacity()==255);
    title.tick(2,true); CHECK(title.opacity()<255);
    for (int i=241; i<420; ++i) title.tick(2,true);
    CHECK(!title.text());
    title.tick(3,true); title.tick(2,true); CHECK(!title.text());
    title.tick(6,true); CHECK(title.textAt(6));
    title.tick(5,true); CHECK(!title.text());

    constexpr char32_t line[]=U"First phrase with punctuation";
    char32_t fitted[]=U"ABCDE";
    CHECK(fit(bitmapMetrics,fitted,5,18)==3 && fitted[2]==U'…');
    const auto wrapped=wrap(bitmapMetrics,line,std::size(line)-1,80);
    CHECK(wrapped.count>=2);
    for (unsigned i=0;i<wrapped.count;++i) CHECK(wrapped.rows[i].width<=80);
    const auto right=dialoguePlacement(59,362,415,215,120,5,true,false);
    CHECK(!right.extendsRight&&right.anchor<=413&&right.y+5*dialogueLeading<=232);
    const auto left=dialoguePlacement(59,362,60,7,120,4,false,true);
    CHECK(left.extendsRight&&left.anchor>=67&&left.y>=16);

    // Actual timer boundaries: 3 ticks per character, 132-tick hold, then next page.
    {
        dialogue20::Data& d=content;d.npcs[0].screen=1;d.npcs[0].triggerW=100;d.npcs[0].triggerH=100;d.npcs[0].reveal=3;d.npcs[0].quoteCount=1;
        d.quotes[0]={dialogue20::Intro,0,0,2};d.lines[0].offset[0]=0;d.lines[1].offset[0]=3;std::memcpy(d.pool,"AB\0C\0",5);
        dialogue20::Conversation c;uint32_t flags=0;
        auto tick=[&](){c.tick(d,1,10,10,18,26,flags,0,0);};
        tick();CHECK(c.active==0&&c.page==0&&c.revealed(d)==0);
        tick();tick();CHECK(c.revealed(d)==0);tick();CHECK(c.revealed(d)==1);
        for(unsigned t=3;t<6+dialogue20::lineHold275-1;++t)tick();
        CHECK(c.page==0&&c.age==137);tick();CHECK(c.page==1&&c.age==0);
        for(unsigned t=0;t<3+dialogue20::lineHold275;++t)tick();
        CHECK(c.active<0&&(flags&(1u<<8)));
        std::memset(&d,0,sizeof(d));
    }
    if (argc==3) {
        auto* file=std::fopen(argv[1],"rb");
        CHECK(file && std::fread(&art,1,sizeof(art),file)==sizeof(art)&&std::fgetc(file)==EOF&&std::fclose(file)==0);
        CHECK(valid(art));
        file=std::fopen(argv[2],"rb");
        CHECK(file&&std::fread(&content,1,sizeof(content),file)==sizeof(content)&&std::fgetc(file)==EOF&&std::fclose(file)==0);
        CHECK(dialogue20::valid(content));
        for (const auto& npc:content.npcs)
            for (unsigned q=npc.firstQuote;q<npc.firstQuote+npc.quoteCount;++q)
                for (unsigned i=0;i<content.quotes[q].count;++i)
                    for (unsigned language=0;language<2;++language) {
                        const char* page=content.pool+content.lines[content.quotes[q].firstLine+i].offset[language];
                        char32_t chars[pageCapacity];
                        unsigned size=0;
                        while (*page) {
                            CHECK(size<pageCapacity);
                            chars[size++]=fromDialogue(static_cast<unsigned char>(*page++));
                        }
                        const auto box=wrap(art.metrics[3],chars,size,npc.bubbleW*272/360);
                        CHECK(box.count&&box.rows[box.count-1].end==size);
                        for (unsigned row=0;row<box.count;++row) CHECK(box.rows[row].width<=npc.bubbleW*272/360);
                    }
        for (const auto& t:content.locations) {
            CHECK(dialogue20::title(content,t.screen,false));
            CHECK(std::strcmp(dialogue20::title(content,t.screen,false),dialogue20::title(content,t.screen,true))!=0
                  || t.screen==15);
        }
    }
}
