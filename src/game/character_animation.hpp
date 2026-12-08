#pragma once
#include "asset_pack.hpp"
#include <algorithm>
namespace animation18 {
// Measured from Reference Lab 0.4, capture 20261201-031903.
// Stock atlas walk cells 20,21,22,21 correspond to x272,320,368,320 at y0.
inline unsigned frameDuration(const assets::Pack& pack, assets::AnimationId state, unsigned frame) {
    if(unsigned(state)>=assets::AnimationCount)return 1;
    const auto& clip = pack.animations[state];
    if(frame>=clip.count||frame>=clip.frames.size())return 1;
    if (state == assets::Walk && pack.richSprites &&
        pack.animations[assets::Idle].frames[0].cell == 19 &&
        clip.count == 4 && clip.loop && clip.frames[0].cell == 20 &&
        clip.frames[1].cell == 21 && clip.frames[2].cell == 22 && clip.frames[3].cell == 21) {
        constexpr unsigned measured[4] = {11, 4, 10, 4};
        return measured[frame];
    }
    return std::max<unsigned>(1, clip.frames[frame].ticks);
}
struct AnimationPlayer {
    assets::AnimationId state = assets::Idle;
    unsigned int frame = 0;
    unsigned int ticks = 0;
    bool left = false;
    unsigned int sceneTick = 0, landingTicks = 0, bumpTicks = 0, idleTicks = 0, stateAge = 0;

    // Presentation-only history: one previous simulation position, no allocation.
    int poseX=0,poseY=0,previousPoseX=0,previousPoseY=0;
    bool poseValid=false,poseAir=false,previousPoseAir=false;
    void advance(const platformer::Player& player, const assets::Pack& pack, int lastX, bool landed, bool bumped) {
        previousPoseX=poseX;previousPoseY=poseY;previousPoseAir=poseValid&&poseAir;
        poseX=player.x;poseY=player.y;poseValid=true;poseAir=!player.grounded;
        ++sceneTick;
        // On the stock profile the observed wall-knock pose persists until landing.
        if (bumpTicks && !pack.richSprites) --bumpTicks;
        if (bumped) bumpTicks=10;
        if (player.grounded) bumpTicks=0;
        const bool walked = player.grounded && lastX != player.x;
        if (landed && pack.richSprites) {
            const auto& landing = pack.animations[assets::Touchdown];
            landingTicks = 0;
            for (unsigned int i = 0; i < std::min<unsigned>(landing.count,landing.frames.size()); ++i)
                landingTicks += landing.frames[i].ticks;
        }
        if (!player.grounded || walked || player.charge || player.recovery)
            landingTicks = 0;
        const auto next = !player.grounded ? (player.vy < 0 ? assets::Rise : assets::Fall) :
                          player.recovery ? assets::Recover :
                          player.charge ? assets::Charge :
                          walked ? assets::Walk : landingTicks ? assets::Touchdown : assets::Idle;
        if (landingTicks) --landingTicks;
        if (next==assets::Idle) idleTicks=(idleTicks+1)%(pack.richSprites?2392u:600u); else idleTicks=0;
        const auto& clip = pack.animations[next];
        if (!player.grounded && player.vx)
            left = player.vx < 0;
        else if (walked)
            left = player.x < lastX;
        const unsigned count=std::min<unsigned>(clip.count,clip.frames.size());
        if (sceneTick == 1 || state != next || frame>=count) {
            state = next;
            frame = ticks = stateAge = 0;
        } else {
            if(stateAge<UINT32_MAX)++stateAge;
            const unsigned duration=frameDuration(pack,state,frame);
            if(ticks+1>=duration){if(count&&(frame+1<count||clip.loop)){frame=(frame+1)%count;ticks=0;}else ticks=duration-1;}else ++ticks;
        }
    }
};

// Mode 0: existing projection. Mode 1: source-pixel alignment. Mode 2:
// experimental half-rate airborne position; physics, pose selection and input stay at 60 Hz.
struct VisualPose {int x,y;};
inline VisualPose presentation(const platformer::Player& shown,const AnimationPlayer& a,unsigned mode){
    using namespace platformer;
    VisualPose p{shown.x,shown.y};
    if(shown.grounded||!mode)return p;
    if(mode==1){p.x=p.x/unit*unit;p.y=p.y/unit*unit;}
    if(mode==2&&a.poseValid&&a.poseAir&&a.previousPoseAir&&a.sceneTick%2==0){
        Player previous=shown;previous.x+=a.previousPoseX-a.poseX;previous.y+=a.previousPoseY-a.poseY;
        if(roomOf(previous)==roomOf(shown)){p.x=previous.x;p.y=previous.y;}
    }
    return p;
}
// PC Sprite.Draw: subtract source pivot in logical coordinates, then ToPoint.
// Q8 coordinates truncate toward zero, including negative clipped sprite edges.
constexpr int logicalPoint(int q8){return q8/platformer::unit*platformer::unit;}
constexpr VisualPose spriteOrigin(int x,int y,int pivotX,int pivotY,bool pc){
    x-=pivotX*platformer::unit;y-=pivotY*platformer::unit;
    return pc?VisualPose{logicalPoint(x),logicalPoint(y)}:VisualPose{x,y};
}
inline unsigned selected(const assets::Pack& pack,const platformer::Player& p,const AnimationPlayer& a,bool original,bool profile){
 const auto state=unsigned(a.state)<assets::AnimationCount?a.state:assets::Idle;
 const auto& clip=pack.animations[state];
 const unsigned frame=a.frame<clip.count&&a.frame<clip.frames.size()?a.frame:0;
 unsigned f=clip.count?clip.frames[frame].cell:0;
 if(f>=pack.sprites.size())f=0;
 if(!original)return f;
 auto has=[&](unsigned i){return i<pack.sprites.size()&&pack.sprites[i].width>0;};
 if(profile&&p.grounded&&p.recovery>0){
   // Original FailState.SetSprite keeps splat until the timer and input gate complete.
   return has(26)?26:f;
 }
 if(!p.grounded&&has(27)&&(profile?p.knocked253:(a.bumpTicks||p.vy>=pack.world.physics.terminal*9/10)))return 27;
 if(profile&&!p.grounded){
   // PC AirAnim uses the body knock flag, and VY > 0 for the fall pose.
   if(p.vy>0&&has(25))return 25;
   if(p.vy<=0&&has(24))return 24;
 }
 if(profile&&a.state==assets::Touchdown&&has(19))return 19;
 if(profile&&a.state==assets::Idle){
   unsigned t=a.idleTicks;
   // PC reference: first gesture after 900 idle ticks, lasts 240 ticks.
   if(t>=900&&t<1140&&has(31))return 31;
   // A second gesture starts after another 900 idle ticks; four complete
   // cycles were captured (32/12/32/12). Its final termination remains unverified.
   if(has(32)&&has(33)&&has(34)&&t>=2040&&t<2392){unsigned i=(t-2040)%88;return i<32?32:i<44?33:i<76?34:33;}
 }
 return f;
}
// Menu confirmation must not become a charged jump in the next simulation frame.
struct JumpGate {bool blocked=false;void arm(bool alreadyCharging){blocked=!alreadyCharging;}bool filter(bool held){if(!held)blocked=false;return held&&!blocked;}};
}
