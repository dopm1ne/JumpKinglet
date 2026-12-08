#pragma once
#include "simulation.hpp"
#include "reference_physics.hpp"
#include <cstdio>
namespace probes253 {
using namespace platformer;
// Isolated deterministic geometry; never modifies the campaign terrain or saves.
// Assertions are invariant checks, not PC trajectory parity.
inline void run(FILE* out){
 static Terrain12 t;static uint64_t rows[90]{};
 auto clear=[&](){for(auto& mask:t.rows)mask.fill(0);t.windRoom.fill(false);for(auto& r:rows)r=0;};
 auto bit=[&](int k,int x,int y){t.rows[k][y]|=1ull<<x;};
 auto floor=[&](){t.rows[Terrain12::Solid][43]=(1ull<<60)-1;};
 World w{rows,2,{358,66,2560,2560,12,36,896,0,1,62,128}};w.controlProfile11=true;w.terrain12=&t;w.parity253=true;w.slopeFidelity022=true;
 auto row=[&](const char* name,bool pass,const char* kind,int a,int b){std::fprintf(out,"%s,%s,%s,%d,%d\n",name,pass?"pass":"fail",kind,a,b);};
 auto body=[&](int x,int y,int vx,int vy,bool ground=false){Player p{};p.x=x*unit;p.y=y*unit;p.vx=vx;p.vy=vy;p.grounded=ground;return p;};
 std::fprintf(out,"case,status,scope,value_a,value_b\n");
 clear();floor();row("hitbox",width253(w)==18*unit&&height253(w)==26*unit&&validSpawn(w,200,318),"dimensions_and_support",width253(w)/unit,height253(w)/unit);
 clear();for(int y=10;y<=20;++y)bit(Terrain12::Solid,30,y);auto p=body(221,100,896,0);step(p,{},w);row("wall_right",p.vx==-448&&validBody(w,p),"invariant",p.x,p.vx);
 p=body(249,100,-896,0);step(p,{},w);row("wall_left",p.vx==448&&validBody(w,p),"invariant",p.x,p.vx);
 clear();for(int x=15;x<40;++x)bit(Terrain12::Solid,x,10);p=body(200,89,896,-3*unit);step(p,{},w);row("ceiling",p.vy>=0&&p.vx==448&&validBody(w,p),"invariant",p.y,p.vy);
 clear();for(int y=10;y<=20;++y)bit(Terrain12::Solid,30,y);for(int x=15;x<40;++x)bit(Terrain12::Solid,x,10);p=body(221,89,896,-3*unit);step(p,{},w);row("corner",validBody(w,p)&&p.vx<=0&&p.vy>=0,"invariant",p.vx,p.vy);
 clear();floor();for(unsigned h:{12u,32u,64u,96u,128u}){p=body(200,318-int(h),0,0);unsigned ticks=0;for(;ticks<180&&!p.grounded;++ticks)step(p,{},w);char n[32];std::snprintf(n,sizeof n,"fall_%u",h);row(n,p.grounded&&validBody(w,p),"landing_ticks_recovery",ticks,p.recovery);}
 p=body(200,308,0,2560);step(p,{},w); // original integer rectangle can touch without collision until next tick
 for(int i=0;i<3&&!p.grounded;++i)step(p,{},w);
 bool recovered=p.recovery==31;for(int i=0;i<30;++i)step(p,{},w);recovered&=p.recovery==1;step(p,{},w);recovered&=p.recovery==1;step(p,{false,true,false},w);row("recovery",recovered&&p.recovery==0,"timer_and_input",p.recovery,p.y);
 clear();floor();t.rows[Terrain12::Snow][43]=t.rows[Terrain12::Solid][43];
 for(int h=1;h<=36;++h){p=body(200,318,0,0,true);bool launch=false;for(int i=0;i<h;++i){step(p,{false,false,true},w);if(!p.grounded){launch=true;break;}}if(!launch){step(p,{},w);launch=!p.grounded;}char n[32];std::snprintf(n,sizeof n,"snow_charge_%d",h);int expected=h<7?0:h<10?int((54*17*unit+175)/350):referenceLaunchY(h);
 row(n,(h<7?!launch:launch&&std::abs(p.vy+expected-66)<=2)&&validBody(w,p),"synthetic_launch_strength",int(launch),p.vy);}
 for(int dir:{-1,1})for(int h=1;h<=36;++h){p=body(200,318,0,0,true);bool launch=false;for(int i=0;i<h;++i){step(p,{dir<0,dir>0,true},w);if(!p.grounded){launch=true;break;}}if(!launch){step(p,{dir<0,dir>0,false},w);launch=!p.grounded;}char n[40];std::snprintf(n,sizeof n,"snow_%s_charge_%d",dir<0?"left":"right",h);int expected=h<7?0:h<10?int((54*17*unit+175)/350):referenceLaunchY(h);
 row(n,(h<7?!launch:launch&&p.vx==dir*896&&std::abs(p.vy+expected-66)<=2)&&validBody(w,p),"synthetic_launch_direction_strength",p.vx,p.vy);}
 clear();floor();t.rows[Terrain12::Ice][43]=t.rows[Terrain12::Solid][43];p=body(200,318,896,0,true);int x=p.x;for(int i=0;i<35;++i)step(p,{},w);row("ice_coast",p.vx==0&&std::abs(p.x-x-63*unit)<=32&&validBody(w,p),"synthetic_braking",p.x-x,p.vx);
 for(int dir:{-1,1}){p=body(200,318,dir*896,0,true);for(int i=0;i<60;++i)step(p,{dir>0,dir<0,false},w);char n[32];std::snprintf(n,sizeof n,"ice_reverse_%d",dir);row(n,dir*p.vx<0&&validBody(w,p),"synthetic_reversal",p.vx,p.x);}

 for(int k:{Terrain12::FloorRise,Terrain12::FloorFall,Terrain12::RoofRise,Terrain12::RoofFall}){clear();bit(k,30,20);p=body(235,k<=Terrain12::FloorFall?130:170,0,k<=Terrain12::FloorFall?3*unit:-3*unit);bool sane=true;for(int i=0;i<8;++i){step(p,{},w);sane&=validBody(w,p);}char n[32];std::snprintf(n,sizeof n,"slope_%d",k);row(n,sane,"synthetic_nonpenetration_only",p.vx,p.vy);}
 clear();t.windRoom[0]=true;w.tick12=0;p=body(200,100,0,0);step(p,{},w);row("wind_not_latched",p.vx==0&&!p.windLatch254,"synthetic_activation",p.vx,p.windLatch254);
 p=body(200,100,0,0);p.windLatch254=true;step(p,{},w);row("wind_acceleration",p.vx==parity253::wind(0)&&p.x>200*unit,"synthetic_natural_phase",p.vx,p.x-200*unit);
 for(unsigned phase:{0u,196u,390u,588u,784u}){p=body(200,100,0,0);p.windLatch254=true;w.tick12=phase;step(p,{},w);char n[32];std::snprintf(n,sizeof n,"wind_phase_%u",phase);row(n,p.vx==parity253::wind(phase),"synthetic_phase",p.vx,parity253::wind(phase));}
 clear();floor();t.rows[Terrain12::Snow][43]=t.rows[Terrain12::Solid][43];t.windRoom[0]=true;w.tick12=0;p=body(200,318,0,0,true);step(p,{},w);row("wind_snow_shelter",p.vx==0&&p.windLatch254,"synthetic_activation",p.vx,p.windLatch254);
 clear();p=body(200,330,0,10*unit);int old=roomOf(p);for(int i=0;i<4;++i)step(p,{},w);row("room_down",roomOf(p)>old&&validBody(w,p),"synthetic_continuous_crossing",old,roomOf(p));
 p=body(200,365,0,-8*unit);old=roomOf(p);for(int i=0;i<6;++i)step(p,{},w);row("room_up",roomOf(p)<old&&validBody(w,p),"synthetic_continuous_crossing",old,roomOf(p));
}
}
