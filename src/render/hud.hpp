#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
namespace hud252 {
// GU color order is ABGR: the low byte is red. Keep the normal HUD white.
constexpr unsigned batteryRgb(bool low){return low?0x005050ffu:0x00ffffffu;}
// Keep the original fade envelope, slightly raise the small location label.
constexpr unsigned locationOpacity(unsigned alpha){return (alpha>255?255:alpha)*2/5;}
// Original 480 × 360 scene coordinates. Draw the eight gray neighbors
// before the white face, using the same logical-to-PSP projection as menus.
constexpr int timerX = 12, timerY = 8;
constexpr unsigned timerOutlineRgb = 0x808080;
struct TimerOffset { int x, y; };
constexpr std::array<TimerOffset, 8> timerOutline{{
    {-1, -1}, {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 0}, {1, 1}
}};

// Main Babe overlay: simulation ticks, HH:MM:SS, optional milliseconds.
inline void timerText(char (&out)[24],uint32_t ticks,bool precise){
 const unsigned seconds=unsigned(ticks/60);const unsigned ms=unsigned(ticks%60)*1000/60;
 if(precise)std::snprintf(out,sizeof(out),"%02u:%02u:%02u.%03u",seconds/3600,seconds/60%60,seconds%60,ms);
 else std::snprintf(out,sizeof(out),"%02u:%02u:%02u",seconds/3600,seconds/60%60,seconds%60);
}

// Time between actual presented frames. No logging, allocation or GPU readback.
struct Fps {
 uint64_t start=0; unsigned frames=0, tenth=0;
 void reset(){start=0;frames=tenth=0;}
 void present(uint64_t now){if(!start||now<=start||now-start>2000000){start=now;frames=0;tenth=0;return;}++frames;const auto elapsed=now-start;if(elapsed>=500000){tenth=unsigned((uint64_t(frames)*10000000+elapsed/2)/elapsed);start=now;frames=0;}}
};
// Reference FadeNode rounds to four intervals (nearest, ties to even).
constexpr unsigned fadeIn(unsigned t,unsigned duration){
 if(!duration||t>=duration)return 255;
 const unsigned numerator=t*4,q=numerator/duration,r=numerator%duration;
 const unsigned rounded=q+unsigned(r*2>duration||(r*2==duration&&(q&1)));
 return rounded*255/4;
}
constexpr unsigned fadeOut(unsigned t,unsigned duration){return fadeIn(t>=duration?0:duration-t,duration);}
constexpr unsigned moveTicks=120,shakeTicks=40,settledTicks=160;
// PlayLogo declares 2.5s; GameTitleScreen then waits 1s before spawning Start.
// Shake implementation itself takes 40 updates; nominal prompt age is 210.
constexpr unsigned readyTicks=210,pressTicks=42;
constexpr int logoOffset(unsigned t){if(t<moveTicks)return 15-int((t+7)/8);if(t<settledTicks){int n=10-int((t-moveTicks)/4);return n%2?n:-n;}return 0;}
constexpr unsigned logoAlpha(unsigned t){return fadeIn(t,moveTicks);}
constexpr unsigned idleAlpha(unsigned t){return t%60<30?255:0;}
constexpr unsigned pressAlpha(unsigned t){return t<40&&t%8<4?255:0;}
}
