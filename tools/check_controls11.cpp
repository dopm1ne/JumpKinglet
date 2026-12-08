#include "control_profile.hpp"
#include <cassert>
#include <cstdio>
using namespace platformer;
int main(){
 std::array<uint64_t,45> floor{};floor[43]=floor[44]=(uint64_t(1)<<60)-1;
 World w{floor.data(),1,{358,66,2560,2560,12,36,896,0,1,62,128}};assert(controls11::compatible(w));w.controlProfile11=true;
 Player p; p.x=200*unit;p.y=43*8*unit-bodyHeight;auto start=p;
 for(int i=0;i<35;i++){step(p,{false,false,true},w);assert(p.grounded&&p.charge==i+1);}
 step(p,{false,false,true},w);assert(!p.grounded&&p.charge==0&&p.vy==-2167);
 auto launch=p;auto max=p.y;int frames=1;while(!p.grounded&&frames<200){step(p,{},w);max=std::min(max,p.y);++frames;}
 assert(p.grounded&&p.y==start.y);printf("auto: launch tick 36; apex %.3f px; airborne/landing %d ticks\n",double(start.y-max)/unit,frames);
 p=start; p.grounded=false;p.y-=5*unit;p.vy=2560;step(p,{},w);assert(p.grounded&&p.recovery==60);auto x=p.x;for(int i=0;i<60;i++){step(p,{false,true,true},w);assert(p.x==x&&p.grounded&&p.charge==0);}step(p,{false,true,true},w);assert(p.charge==1);printf("hard landing: 60 ticks locked\n");
 w.controlProfile11=false;p=start;for(int i=0;i<50;i++)step(p,{false,false,true},w);assert(p.grounded&&p.charge==36);step(p,{},w);assert(p.vy==launch.vy);printf("legacy: manual release unchanged\n");
 controls11::LocationIntro l;l.tick(1,true);assert(!l.text());l.tick(2,true);assert(l.textAt(2));for(int i=0;i<180;i++)l.tick(2,true);assert(l.textAt(2)&&l.opacity()==255);l.tick(6,true);assert(l.textAt(6));l.tick(2,true);assert(!l.textAt(2));puts("location intro: passed");
}
