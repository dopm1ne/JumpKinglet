#pragma once
#include "simulation.hpp"
#include <cstdint>
namespace special15 {
struct Rect {int16_t x,y,w,h;};
struct Entry {uint16_t screen,u,v,w,h;int16_t x,y;uint16_t count,kind,bit;Rect rect[4];};
struct Data {uint16_t pixels[512*256];uint16_t magic,count;Entry entries[16];};
static_assert(sizeof(Entry)==52&&sizeof(Data)==262980);
inline bool valid(const Data& d){if(d.magic!=0x1515||d.count>16)return false;unsigned used=0;for(unsigned i=0;i<d.count;++i){auto& e=d.entries[i];if(e.screen<1||e.screen>43||!e.w||!e.h||e.u+e.w>512||e.v+e.h>256||e.x<-512||e.x>512||e.y<-512||e.y>512||e.kind>1||e.count<1||e.count>4||e.bit>8||(used&(1u<<e.bit)))return false;used|=1u<<e.bit;for(unsigned j=0;j<e.count;++j){auto& b=e.rect[j];if(b.w<=0||b.h<=0||b.x<-512||b.x>1024||b.y<-512||b.y>1024||b.w>512||b.h>512)return false;}}return true;}
inline bool touches(const Entry& e,const platformer::Player& p,int screen){using namespace platformer;if(screen!=e.screen)return false;int x=p.x,y=p.y-roomOf(p)*roomHeight*unit;for(unsigned i=0;i<e.count;++i){auto& b=e.rect[i];if(x<(b.x+b.w)*unit&&x+bodyWidth>b.x*unit&&y<(b.y+b.h)*unit&&y+bodyHeight>b.y*unit)return true;}return false;}
inline uint32_t discover(const Data& d,const platformer::Player& p,int screen,uint32_t previous){for(unsigned i=0;i<d.count;++i)if(touches(d.entries[i],p,screen))previous|=1u<<d.entries[i].bit;return previous;}
}
