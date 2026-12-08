#pragma once
#include "simulation.hpp"
#include "asset_pack.hpp"
#include <algorithm>
namespace controls11 {
inline bool compatible(const platformer::World& w) {
    const auto& p=w.physics;
    return p.walk==358 && p.gravity==66 && p.terminal==2560 && p.hardLanding==2560 && p.recovery==12 && p.chargeFrames==36 && p.jumpX==896 && p.chargeX==0 && p.jumpY==1 && p.chargeY==62 && p.rebound==128;
}
inline bool originalSprites(const assets::Pack& p) { return p.richSprites && p.animations[assets::Idle].frames[0].cell==19; }
struct Location { int unlock; const char* title; };
// Main campaign: introduction triggers from the supplied location_settings.xml.
inline constexpr Location locations[]={{2,"Redcrown Woods"},{6,"Colossal Drain"},{11,"False King's Keep"},{15,"Bargainburg"},{20,"Great Frontier"},{26,"Windswept Bluff"},{27,"Stormwall Pass"},{33,"Chapel Perilous"},{37,"Blue Ruin"},{40,"The Tower"}};
struct LocationIntro {
    static constexpr int fadeInTicks=60, stayTicks=180, fadeOutTicks=180;
    static constexpr int duration=fadeInTicks+stayTicks+fadeOutTicks;
    int active=-1, age=0, lastScreen=-1, highestUnlock=0;
    bool notifyKnown=false, small=false; int currentZone=-1;
    static int zoneAt(int screen){int z=-1;for(unsigned i=0;i<std::size(locations);++i)if(screen>=locations[i].unlock)z=int(i);return z;}
    int titleScreen() const {return active<0?0:locations[active].unlock;}
    int limit() const {return small?360:duration;}
    void dismiss() {active=-1; age=0;}
    void tick(int screen, bool grounded) {
        if(notifyKnown){
            lastScreen=screen;const int zone=zoneAt(screen);
            if(grounded&&zone>=0&&screen==locations[zone].unlock&&screen>highestUnlock){highestUnlock=screen;currentZone=zone;active=zone;small=false;age=1;return;}
            if(grounded&&zone!=currentZone){currentZone=zone;dismiss();if(zone>=0 && locations[zone].unlock<=highestUnlock){active=zone;small=true;age=1;return;}}
            if(active>=0){if(++age>=limit())dismiss();return;}
            if(grounded&&zone>=0&&screen==locations[zone].unlock&&screen>highestUnlock){highestUnlock=screen;active=zone;small=false;age=1;}
            return;
        }
        if (screen != lastScreen) { lastScreen=screen; active=-1; age=0; }
        if (active>=0) {
            if (++age>=duration) active=-1;
            return;
        }
        if (!grounded || screen<=highestUnlock) return;
        for (unsigned i=0; i<std::size(locations); ++i)
            if (screen == locations[i].unlock) {
                highestUnlock=screen; active=int(i); age=1;
                break;
            }
    }
    const char* text() const {return active>=0 ? locations[active].title : nullptr;}
    const char* textAt(int screen) const {return screen==lastScreen ? text() : nullptr;}
    int opacity() const {
        if (active<0) return 0;
        if (age<fadeInTicks) return age*255/fadeInTicks;
        const int stay=small?120:stayTicks;
        if (age<=fadeInTicks+stay) return 255;
        return (limit()-age)*255/fadeOutTicks;
    }
};
}
