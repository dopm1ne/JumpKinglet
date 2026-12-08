#pragma once
#include "run_statistics.hpp"
#include <cstring>
#include <iterator>
namespace experience13 {
// Practice state is isolated from the classic save and achievements.
struct Practice {
 bool active=false; platformer::Player classic{},mark{}; session09::Stats classicStats{},markStats{};
 void enter(platformer::Player& p,session09::Stats& s,const platformer::Player& spawn){if(active)return;classic=p;classicStats=s;p=spawn;s={};mark=p;markStats=s;active=true;}
 void leave(platformer::Player& p,session09::Stats& s){if(active){p=classic;s=classicStats;active=false;}}
 void setMark(const platformer::Player& p,const session09::Stats& s){mark=p;markStats=s;}
 void restore(platformer::Player& p,session09::Stats& s)const{p=mark;s=markStats;}
};
// One byte per run of 1..32 ticks; low three bits are input. Fixed storage, no frame I/O.
struct Replay {
 static constexpr size_t capacity=32768;
 std::array<uint8_t,capacity> runs{};size_t count=0,index=0;unsigned remaining=0;uint32_t ticks=0;
 platformer::Player start{}; session09::Stats startStats{};bool recording=false,playing=false,overflow=false;
 static uint8_t bits(platformer::Input i){return uint8_t(i.left|(i.right<<1)|(i.jump<<2));}
 void begin(const platformer::Player& p,const session09::Stats& s){start=p;startStats=s;count=index=remaining=ticks=0;recording=true;playing=overflow=false;}
 void stop(){recording=playing=false;}
 void add(platformer::Input i){if(!recording)return;auto b=bits(i);if(count&&(runs[count-1]&7)==b&&(runs[count-1]>>3)<31)runs[count-1]+=8;else if(count<capacity)runs[count++]=b;else{recording=false;overflow=true;return;}++ticks;}
 bool play(platformer::Player& p,session09::Stats& s){if(!count||overflow)return false;recording=false;playing=true;index=remaining=0;p=start;s=startStats;return true;}
 bool next(platformer::Input& i){if(!playing)return false;if(!remaining){if(index==count){playing=false;return false;}remaining=1+(runs[index]>>3);}auto b=runs[index]&7;i={bool(b&1),bool(b&2),bool(b&4)};if(!--remaining)++index;return true;}
 // Export for offline diagnosis. This is not a cross-version replay format.
 bool exportFile(int campaign)const {if(!count||overflow)return false;char name[64];std::snprintf(name,sizeof(name),"jk13-practice-%d.rpl",campaign);int fd=open(name,O_WRONLY|O_CREAT|O_TRUNC,0666);if(fd<0)return false;uint32_t h[]={0x31524b4a,uint32_t(count),ticks,uint32_t(start.x),uint32_t(start.y),uint32_t(start.vx),uint32_t(start.vy),uint32_t(start.charge),uint32_t(start.recovery),uint32_t(start.grounded),startStats.ticks,startStats.jumps,startStats.falls,startStats.best,startStats.awards};bool ok=write(fd,h,sizeof(h))==sizeof(h)&&write(fd,runs.data(),count)==int(count);return close(fd)==0&&ok;}
};
struct Menu {
 enum Page {Title,Main,Pause,Options,Confirm,Controls,Slots,Credits,Summary,Extras,Inventory,Attribution,Graphics,Audio,InGame,Intro};
 enum OptionIndex {
     NoOption = -1,
     MusicVolume = 0,
     SoundVolume = 1,
     BatteryIndicator = 2,
     ExperimentalClock = 3,
     ProgressIndicator = 5,
     ParallaxMotion = 6,
     Language = 7,
     FrameRateIndicator = 8,
     TimerDisplay = 9
 };
 Page page=Title,back=Main,slotBack=Main,extrasBack=Main,confirmBack=Main;
 int selected=0,creditsPage=0; bool music=true,sfx=true,eco=false,quitConfirm278=false;
 // Clock experimentation is available only when explicitly enabled by a developer build.
 bool experimentalClock=false;
 static constexpr int mainCount=5,pauseCount=5,controlCount=5;
 int entries()const {switch(page){case Main:return mainCount;case Pause:return pauseCount;case Options:return 5;case Slots:return 1;case Controls:return controlCount;case Confirm:return 2;case Extras:return 5;case Inventory:return 5;case Graphics:return experimentalClock?3:2;case Audio:return 3;case InGame:return 6;default:return 1;}}
 void go(Page p){page=p==Slots?Main:p;selected=0;}
 void move(int d){selected=(selected+d+entries())%entries();}
 bool pauseBackdrop()const {switch(page){case Pause:return true;case Options:case Controls:case Graphics:case Audio:case InGame:return back==Pause;case Extras:case Summary:case Credits:case Attribution:case Inventory:return extrasBack==Pause;case Slots:return slotBack==Pause;case Confirm:return confirmBack==Pause;default:return false;}}
 int optionIndex() const {
     switch (page) {
     case Graphics:
         if (selected == 0)
             return ParallaxMotion;
         return experimentalClock && selected == 1 ? ExperimentalClock : NoOption;
     case Audio:
         if (selected == 0)
             return MusicVolume;
         return selected == 1 ? SoundVolume : NoOption;
     case InGame: {
         constexpr OptionIndex options[] = {
             BatteryIndicator, ProgressIndicator, Language, FrameRateIndicator, TimerDisplay
         };
         return selected >= 0 && selected < int(std::size(options)) ? options[selected] : NoOption;
     }
     default:
         return NoOption;
     }
 }
};
// Low-battery HUD color and one-shot protective save use the same hysteresis.
// Reset only after charging or recovery; no modal alert is necessary.
struct Battery {bool latched=false;bool check(int percent,bool external){if(external||percent>12){latched=false;return false;}if(percent>=0&&percent<=8&&!latched){latched=true;return true;}return false;}};
}
