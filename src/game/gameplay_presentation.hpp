#pragma once
#include "simulation.hpp"
#include <algorithm>
namespace polish17 {
// A bounded, deterministic nearest-free search, only invoked on explicit exit from flight.
inline bool endFlight(platformer::Player& p,const platformer::World& w){
 using namespace platformer;
 Player q=p; q.vx=q.vy=q.charge=q.recovery=0;q.grounded=false;
 auto tryAt=[&](int x,int y){if(x<0||y<0||x>roomWidth*unit-bodyWidth||y>w.roomCount*roomHeight*unit-bodyHeight)return false; q.x=x;q.y=y;if(!validBody(w,q))return false;Player down=q;down.y+=1;q.grounded=!validBody(w,down);p=q;return true;};
 const int x=p.x,y=p.y;if(tryAt(x,y))return true;
 for(int r=1;r<=64;++r)for(int dx=-r;dx<=r;++dx){int dy=r-std::abs(dx);if(tryAt(x+dx*unit,y-dy*unit)||(dy&&tryAt(x+dx*unit,y+dy*unit)))return true;}
 return false; // retain noclip, never teleport back or enter invalid geometry
}
}
