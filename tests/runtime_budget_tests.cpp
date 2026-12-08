#include "runtime_budget.hpp"
#include <cassert>
#include <array>
int main(){using namespace perf232;
 std::array<uint16_t,32*16> p{};
 assert(transparentSheet(p.data(),p.size()));assert(!transparentSheet(nullptr,0));p.back()=0x1000;assert(!transparentSheet(p.data(),p.size()));p.back()=0x0fff;assert(transparentSheet(p.data(),p.size()));p.back()=0;
 for(unsigned y=4;y<8;++y)for(unsigned x=8;x<16;++x)p[offset16(32,x,y)]=0xf123;
 auto b=alphaBounds(p.data(),32,0,0,32,16);assert(b.x0==8&&b.x1==16&&b.y0==4&&b.y1==8);
 assert(alphaBounds(p.data(),32,16,0,16,16).empty());
 auto c=crop({0,0,24,12},b,32,16);assert(!c.empty()&&c.x0<6&&c.x1>12&&area(c)<288);
 for(unsigned y=1;y<5;++y)for(unsigned x=0;x<32;++x)p[offset16(32,x,y)]=0xffff;
 auto o=opaqueRows(p.data(),32,32,16);assert(o.y0==1&&o.y1==5);
 assert(omitCovered({3,3,9,8},{0,0,10,5}).y0==5);assert(omitCovered({3,3,9,8},{0,0,10,9}).empty());assert(omitCovered({3,3,9,8},{0,4,10,5}).y0==3);
 assert(aligned64(65)==128&&fits(64,64,128)&&!fits(64,65,128));
 Ending e;assert(!e.active);e.begin();e.tick(60);assert(e.bars()==24&&e.fade()==0&&!e.summary());e.tick(120);assert(e.fade()==127&&!e.summary());e.tick(120);assert(e.summary()&&e.fade()==255);e.tick(999);assert(e.age==300);
 assert(modes[0]==31&&modes[5]==511&&modes[6]==31);
}
