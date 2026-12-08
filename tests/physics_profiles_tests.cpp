#include "physics_profiles.hpp"
#include "control_profile.hpp"
#include "abandon_run.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <unistd.h>
using namespace platformer;
int main(){
 assert(referenceLaunchY(1)==124&&referenceLaunchY(12)==808&&referenceLaunchY(36)==2238);
 assert(physics250::releaseDirection(physics250::push(0,1),0)==1);
 assert(physics250::releaseDirection(physics250::push(2,-1),0)==-1);
 assert(physics250::releaseDirection(2<<6,0)==0);
 assert(physics250::snowLaunch(6,500)==0&&physics250::snowLaunch(7,500)==671&&physics250::snowLaunch(10,682)==682);
 static Terrain12 terrain;static uint64_t rows[45]{};rows[43]=rows[44]=(1ull<<60)-1;terrain.rows[Terrain12::Solid][43]=terrain.rows[Terrain12::Solid][44]=rows[43];
 World w{rows,1,{358,66,2560,2560,12,36,896,0,1,62,128}};w.controlProfile11=true;w.terrain12=&terrain;
 Player p{};p.x=200*unit;p.y=344*unit-bodyHeight;p.grounded=true;
 for(int i=0;i<12;++i)step(p,{false,true,true},w);step(p,{},w);assert(!p.grounded&&p.vx==896);
 p={};p.x=200*unit;p.y=344*unit-bodyHeight-10*unit;p.vy=2560;p.grounded=false;step(p,{},w);assert(p.grounded&&p.recovery==31);
 for(int i=0;i<30;++i)step(p,{},w);assert(p.recovery==1);for(int i=0;i<80;++i)step(p,{},w);assert(p.recovery==1);step(p,{false,true,false},w);assert(p.recovery==0);
 p={};p.x=200*unit;p.y=344*unit-bodyHeight;p.grounded=true;int launches=0;for(int i=0;i<300;++i){bool g=p.grounded;step(p,{false,false,true},w);if(g&&!p.grounded&&p.vy<0)++launches;}assert(launches==1);
 terrain.rows[Terrain12::Snow][43]=rows[43];p={};p.x=200*unit;p.y=344*unit-bodyHeight;p.grounded=true;for(int i=0;i<7;++i)step(p,{false,false,true},w);step(p,{},w);assert(p.vy==-671+66);terrain.rows[Terrain12::Snow][43]=0;
 terrain.rows[Terrain12::Ice][43]=rows[43];p={};p.x=200*unit;p.y=344*unit-bodyHeight;p.grounded=true;p.vx=384;step(p,{false,false,true},w);int v=p.vx;step(p,{},w);assert(!p.grounded&&p.vx==v);
 controls11::LocationIntro l;l.notifyKnown=true;l.tick(2,true);assert(l.text()&&!l.small);l.tick(6,true);assert(l.text()&&!l.small);l.tick(4,true);assert(l.text()&&l.small&&l.titleScreen()==2);l.tick(5,true);assert(l.text()&&l.small);l={};l.notifyKnown=true;l.highestUnlock=15;l.tick(17,true);assert(l.small&&l.titleScreen()==15);
 char tmp[]="/tmp/jk250-save-XXXXXX";assert(mkdtemp(tmp));assert(chdir(tmp)==0);session10::Store s;std::strcpy(s.prefix,"jk15-p2-4-test");s.key=123;for(auto n:{"jk15-p2-4-test-a.sav","jk15-p2-4-test-b.sav","jk15-p3-4-test-a.sav"}){auto f=fopen(n,"wb");assert(f);fclose(f);}assert(giveup250::abandon(s,4,1));assert(access("jk15-p2-4-test-a.sav",F_OK)!=0&&access("jk15-p2-4-test-a.sav.abandoned-000",F_OK)==0&&access("jk15-p3-4-test-a.sav",F_OK)==0);puts("physics250: verified");
}
