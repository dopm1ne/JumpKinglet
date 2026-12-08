#include "hud.hpp"
#include "hud_indicators.hpp"
#include "hud_gutters.hpp"
#include <limits>
#include "settings.hpp"
#include "game_session.hpp"
#include "test_check.hpp"
#include <cstring>
static void gutterTests(){
    using namespace hud252;
    static_assert(batteryRgb(false)==0x00ffffffu&&batteryRgb(true)==0x005050ffu);
    static_assert(locationOpacity(0)==0&&locationOpacity(127)==50&&locationOpacity(255)==102&&locationOpacity(999)==102);
    experience13::Battery battery;
    JK_CHECK(!battery.check(-1,false)&&!battery.latched);
    JK_CHECK(!battery.check(9,false)&&!battery.latched);
    JK_CHECK(battery.check(8,false)&&battery.latched);
    JK_CHECK(!battery.check(7,false)&&battery.latched);
    JK_CHECK(!battery.check(12,false)&&battery.latched);
    JK_CHECK(!battery.check(13,false)&&!battery.latched);
    JK_CHECK(battery.check(8,false)&&battery.latched);
    JK_CHECK(!battery.check(8,true)&&!battery.latched);
    JK_CHECK(leftGutter.x==0&&leftGutter.width==59&&rightGutter.x==421&&rightGutter.width==59);
    JK_CHECK(topY + 16 < bottomY);
    const char* minutes = "00:14:";
    const char* seconds = "32.150";
    JK_CHECK(bitmapFits("100.00%",rightGutter)&&bitmapFits("100%",rightGutter)&&bitmapFits("59.9 FPS",leftGutter));
    static ui20::Data fonts{};
    fonts.metrics[0]=fonts.metrics[1]=ui20::bitmapMetrics;
    JK_CHECK(gutterFace(&fonts,leftGutter,minutes,seconds)==GutterFace::Menu);
    for(auto& glyph:fonts.metrics[0]){glyph.body=12;glyph.w=11;glyph.h=10;}
    JK_CHECK(gutterFace(&fonts,leftGutter,minutes,seconds)==GutterFace::Small);
    for(auto& glyph:fonts.metrics[1]){glyph.cx=-30;glyph.w=5;glyph.h=7;}
    JK_CHECK(gutterFace(&fonts,leftGutter,minutes,seconds)==GutterFace::Bitmap);
    JK_CHECK(gutterFace(nullptr,leftGutter,minutes,seconds)==GutterFace::Bitmap);
}

static void timerTests() {
    using namespace hud252;
    static_assert(timerX == 12 && timerY == 8 && timerOutlineRgb == 0x808080);
    static_assert(timerOutline.size() == 8);
    unsigned outlineMask = 0;
    for (auto offset : timerOutline) {
        JK_CHECK(offset.x >= -1 && offset.x <= 1 && offset.y >= -1 && offset.y <= 1);
        outlineMask |= 1u << ((offset.y + 1) * 3 + offset.x + 1);
    }
    JK_CHECK(outlineMask == (0x1ffu & ~(1u << 4)));

    struct Sample { uint32_t ticks; bool precise; const char* expected; };
    constexpr Sample samples[]{
        {0, false, "00:00:00"}, {0, true, "00:00:00.000"},
        {(14u * 60 + 32) * 60 + 9, true, "00:14:32.150"},
        {3661u * 60, false, "01:01:01"}, {61u * 60 + 30, true, "00:01:01.500"},
        {100u * 3600 * 60, false, "100:00:00"},
        {std::numeric_limits<uint32_t>::max(), true, "19884:06:28.250"},
    };
    for (const auto& sample : samples) {
        char clock[24];
        timerText(clock, sample.ticks, sample.precise);
        JK_CHECK(std::strcmp(clock, sample.expected) == 0);
    }
}

static void indicatorTests(){
    using namespace hud252;
    char value[12];
    indicatorText(value,Indicator::Fps,599);JK_CHECK(std::strcmp(value,"60 FPS")==0);
    indicatorText(value,Indicator::Fps,0);JK_CHECK(std::strcmp(value,"-- FPS")==0);
    indicatorText(value,Indicator::Fps,9995);JK_CHECK(std::strcmp(value,"99+ FPS")==0);
    indicatorText(value,Indicator::Progress,310);JK_CHECK(std::strcmp(value,"3.1%")==0);
    indicatorText(value,Indicator::Progress,9999);JK_CHECK(std::strcmp(value,"99.9%")==0);
    indicatorText(value,Indicator::Progress,10000);JK_CHECK(std::strcmp(value,"100.0%")==0);
    indicatorText(value,Indicator::Battery,96);JK_CHECK(std::strcmp(value,"96%")==0);
    static ui20::Data fonts{};
    for(unsigned f=0;f<2;++f)for(auto& g:fonts.metrics[f]){
        g.w=5;g.h=11;g.cx=-2;g.cy=-3;g.body=6;
    }
    const auto style=indicatorStyle(&fonts);JK_CHECK(style.valid);
    for(const auto kind:{Indicator::Progress,Indicator::Fps,Indicator::Battery}){
        IndicatorCache cache;
        const auto gutter=kind==Indicator::Fps?leftGutter:rightGutter;
        const int y=kind==Indicator::Progress?indicatorMargin:indicatorBottom;
        const int end=kind==Indicator::Battery?100:10000;
        for(int i=0;i<=end;++i){
            char expected[12];indicatorText(expected,kind,i);
            const bool changed=std::strcmp(cache.text,expected)!=0;
            JK_CHECK(cache.update(kind,i,&fonts,style)==changed);
            JK_CHECK(std::strcmp(cache.text,expected)==0);
            JK_CHECK(!cache.update(kind,i,&fonts,style));
            JK_CHECK(cache.geometry.count>0);
            for(unsigned j=0;j<cache.geometry.count;++j){
                const auto q=cache.geometry.quads[j];
                JK_CHECK(q.x>=gutter.x+indicatorMargin&&q.x2<=gutter.x+gutter.width-indicatorMargin);
                JK_CHECK(q.y>=y&&q.y2<=y+indicatorHeight);
                JK_CHECK(q.x2>q.x&&q.y2>q.y);
            }
        }
    }
    JK_CHECK(!indicatorStyle(nullptr).valid);
}
int main(){indicatorTests();gutterTests();timerTests();hud252::Fps f;f.present(1000000);for(unsigned i=1;i<=30;++i)f.present(1000000+i*16684);JK_CHECK(f.tenth==599);f.reset();JK_CHECK(!f.tenth);f.present(1000000);for(unsigned i=1;i<=15;++i)f.present(1000000+i*33334);JK_CHECK(f.tenth==300);f.present(4000000);JK_CHECK(!f.tenth);JK_CHECK(hud252::logoOffset(0)==15&&hud252::logoOffset(60)>0&&hud252::logoOffset(119)==0&&hud252::logoOffset(120)==-10&&hud252::logoOffset(124)==9&&hud252::logoOffset(160)==0&&hud252::readyTicks==210&&hud252::pressTicks==42);JK_CHECK(hud252::logoAlpha(0)==0&&hud252::logoAlpha(120)==255);JK_CHECK(hud252::logoAlpha(15)==0&&hud252::logoAlpha(16)==63&&hud252::logoAlpha(45)==127&&hud252::logoAlpha(75)==127&&hud252::logoAlpha(105)==255);JK_CHECK(hud252::idleAlpha(29)==255&&hud252::idleAlpha(30)==0&&hud252::idleAlpha(60)==255);JK_CHECK(hud252::pressAlpha(4)==0&&hud252::pressAlpha(8)==255&&hud252::pressAlpha(40)==0);experience13::Menu m;m.go(experience13::Menu::InGame);JK_CHECK(m.entries()==6);m.selected=3;JK_CHECK(m.optionIndex()==8);m.move(1);JK_CHECK(m.optionIndex()==9);m.move(1);JK_CHECK(m.optionIndex()==-1);game_settings::Config c;c.fps=true;c.timer=2;c.disabledOutfits=5;c.progress=ui20::Progress::Height;game_settings::Store st;JK_CHECK(st.save(c));game_settings::Config d;game_settings::Store rd;JK_CHECK(rd.load(d)&&d.fps&&d.timer==2&&d.disabledOutfits==5&&d.progress==ui20::Progress::Height);c.fps=false;c.timer=0;JK_CHECK(st.save(c));JK_CHECK(rd.load(d)&&!d.fps&&d.timer==0);std::remove("jk201-options-a.cfg");std::remove("jk201-options-b.cfg");}
