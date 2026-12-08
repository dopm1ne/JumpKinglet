#pragma once
#include "simulation.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
namespace dev255 {
// No allocations. All searches are explicit user actions, never per-frame.
inline int screen(const platformer::World& w,const platformer::Player& p){return w.roomCount-platformer::roomOf(p);}
inline int wrap(int n,int count){return count>0?(n%count+count)%count:0;}
inline bool inRoom(const platformer::World& w,const platformer::Player& p,int s){using namespace platformer;return s>=1&&s<=w.roomCount&&p.x>=0&&p.x+width253(w)<=roomWidth*unit&&p.y>=(w.roomCount-s)*roomHeight*unit&&p.y+height253(w)<=(w.roomCount-s+1)*roomHeight*unit;}
inline platformer::Player resetAt(int x,int y,bool ground){platformer::Player p{};p.x=x;p.y=y;p.grounded=ground;return p;}
// Nearest supported position inside target screen satisfying optional condition.
template<class Predicate> bool supported(const platformer::World& w,int s,int tx,int ty,platformer::Player& out,Predicate allow){using namespace platformer;if(s<1||s>w.roomCount)return false;const int top=(w.roomCount-s)*roomHeight;int best=INT_MAX;Player result{};for(int y=0;y<=roomHeight-height253(w)/unit;++y)for(int x=0;x<=roomWidth-width253(w)/unit;++x){int score=std::abs(x-tx)+std::abs(y-ty);if(score>=best||!allow(x,y))continue;if(!validSpawn(w,x,top+y))continue;result=resetAt(x*unit,(top+y)*unit,true);if(!inRoom(w,result,s)||!validBody(w,result))continue;best=score;if(!best){out=result;return true;}}if(best==INT_MAX)return false;out=result;return true;}
inline bool supported(const platformer::World& w,int s,int x,int y,platformer::Player& out){return supported(w,s,x,y,out,[](int,int){return true;});}
inline bool releaseFlight(const platformer::World& w,platformer::Player& p){using namespace platformer;const int s=screen(w,p);auto attempt=[&](int x,int y){auto q=resetAt(x,y,false);if(!inRoom(w,q,s)||!validBody(w,q))return false;q.grounded=validSpawn(w,x/unit,y/unit);p=q;return true;};const int x=p.x,y=p.y;if(attempt(x,y))return true;for(int r=1;r<=64;++r)for(int dx=-r;dx<=r;++dx){int dy=r-std::abs(dx);if(attempt(x+dx*unit,y-dy*unit)||(dy&&attempt(x+dx*unit,y+dy*unit)))return true;}return false;}
inline bool drop(const platformer::World& w,platformer::Player& p,int height){using namespace platformer;const int s=screen(w,p);auto q=resetAt(p.x,p.y-height*unit,false);if(!inRoom(w,q,s)||!validBody(w,q))return false;p=q;return true;}
struct Panel {bool enabled=false,open=false,hitbox=false,terrain=false,hud=true,frozen=false,shot=false;int selected=0,target=1,npc=0,progress=15,raven=0,dropHeight=96;const char* status="Ready";};
inline constexpr const char* labels[]={"Screen / teleport","Noclip flight","Drop height / release","Hitbox overlay","Terrain overlay","Physics HUD","Freeze / R step","NPC / approach","NPC max progress","Raven stage / approach","Grant ring","Grant outfits","Reset items and dialogue","Preview ending","Capture gameplay","Resume"};
inline constexpr int count=sizeof(labels)/sizeof(labels[0]);
}
