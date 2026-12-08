#pragma once
#include "simulation.hpp"
#include <algorithm>
namespace fidelity022 {
// Q8 approximation to original 0.1 and 0.2 px/tick; no pack or save changes.
constexpr int iceFriction=26, iceAcceleration=51;
constexpr int towards(int v,int target,int d) {
    return v<target?std::min(v+d,target):std::max(v-d,target);
}
constexpr int iceInput(int v,int direction) {
    const int target=direction*platformer::referenceWalk;
    if(!direction || (direction*v>0 && direction*v>=platformer::referenceWalk))return v;
    return towards(v,target,iceAcceleration);
}
// Projection onto a 45-degree floor tangent. Experimental collision adapter:
// direction -1 means downhill left; +1 downhill right. Preserve tangent velocity.
struct Slide {int x,y;bool inward;};
constexpr Slide projectFloor(int vx,int vy,int direction) {
    if(direction!=1 && direction!=-1)return {vx,vy,false};
    if(vy-direction*vx<=0)return {vx,vy,false};
    const int x=(vx+direction*vy)/2;
    return {x,direction*x,true};
}
// Original normal ending: screen 42 (zero based from bottom), hitbox center >= 336, on ground.
// Predicate only; do not mark a completed run or fake a cinematic.
constexpr bool endingEligible(int screen0,int centerX,bool grounded) {
    return screen0==42 && centerX>=336 && grounded;
}
}
