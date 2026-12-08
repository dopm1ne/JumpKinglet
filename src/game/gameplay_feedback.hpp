#pragma once
#include "simulation.hpp"
#include <cstdio>
#include <cstdint>
#include <array>
namespace feedback10 {
// Capture only when requested; zero file I/O while recording the fixed-tick path.
struct Trace {
 struct Row {int x,y,vx,vy,charge,recovery,grounded,buttons,room,animState,sprite,animTick,facingLeft;};
 std::array<Row,8192> rows{};unsigned n=0;bool active=false,truncated=false;unsigned status=0;
 void begin(){n=0;active=true;truncated=false;status=0;}
 void add(const platformer::Player& p,platformer::Input i,int animState=0,int sprite=0,int animTick=0,int facingLeft=0){if(!active)return;if(n==rows.size()){truncated=true;return;}rows[n++]={p.x,p.y,p.vx,p.vy,p.charge,p.recovery,int(p.grounded),int(i.left)+2*int(i.right)+4*int(i.jump),platformer::roomOf(p),animState,sprite,animTick,facingLeft};}
 void finish(){active=false;FILE* f=std::fopen("jk-physics10.csv","w");if(!f){status=2;return;}bool ok=std::fprintf(f,"tick,x256,y256,vx256,vy256,charge,recovery,grounded,buttons,room,anim_state,sprite,anim_tick,facing_left\n")>0;for(unsigned i=0;i<n&&ok;++i){auto& r=rows[i];ok=std::fprintf(f,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",i,r.x,r.y,r.vx,r.vy,r.charge,r.recovery,r.grounded,r.buttons,r.room,r.animState,r.sprite,r.animTick,r.facingLeft)>0;}status=(std::fclose(f)==0&&ok)?(truncated?3:1):2;}
};
inline bool fastFall(const platformer::Player& p,const platformer::Physics& ph){return !p.grounded&&p.vy>=ph.terminal*9/10;}
}
