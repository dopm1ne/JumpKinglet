#include "character_animation.hpp"
#include "settings.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#v);std::exit(1);}}while(0)
using namespace platformer;using namespace animation18;
static assets::Pack pack;
int main(){
 for(auto& a:pack.animations){a.count=1;a.loop=0;a.frames[0]={19,5};}
 auto& walk=pack.animations[assets::Walk];walk.count=4;walk.loop=1;walk.frames[0]={20,5};walk.frames[1]={21,5};walk.frames[2]={22,5};walk.frames[3]={21,5};
 for(unsigned i=19;i<=34;++i)pack.sprites[i].width=48;
 auto& idle=pack.animations[assets::Idle];idle.count=2;idle.loop=1;
 idle.frames[0]={19,2};idle.frames[1]={31,3};
 Player standing;AnimationPlayer timed;
 for(unsigned i=0;i<10;++i){
  timed.advance(standing,pack,standing.x,false,false);
  const auto offset=i%5;
  CHECK(timed.frame==(offset>=2) && timed.ticks==(offset>=2?offset-2:offset));
 }
 idle.count=1;idle.loop=0;idle.frames[0]={19,5};
 Player p;AnimationPlayer a;pack.richSprites=true;
 for(int i=1;i<=2392;++i){a.advance(p,pack,p.x,false,false);auto f=selected(pack,p,a,true,true);
   if(i==899||i==1140||i==2039)CHECK(f==19);
   if(i==900||i==1139)CHECK(f==31);
   if(i==2040||i==2071||i==2128)CHECK(f==32);
   if(i==2072||i==2116)CHECK(f==33);
   if(i==2084||i==2115)CHECK(f==34);
 }CHECK(a.idleTicks==0);pack.richSprites=false;
 for(int i=0;i<20;++i){a.advance(p,pack,p.x-1,false,false);CHECK(a.state==assets::Walk&&a.frame==unsigned(i/5)&&a.ticks==unsigned(i%5));}a.advance(p,pack,p.x-1,false,false);CHECK(a.frame==0&&a.ticks==0);
 pack.richSprites=true;AnimationPlayer measured;
 constexpr unsigned expected[]={11,4,10,4};
 for(unsigned cycle=0;cycle<2;++cycle)for(unsigned f=0;f<4;++f)for(unsigned tick=0;tick<expected[f];++tick){
   measured.advance(p,pack,p.x-1,false,false);
   CHECK(measured.state==assets::Walk && measured.frame==f && measured.ticks==tick);
 }
 measured.advance(p,pack,p.x-1,false,false);CHECK(measured.frame==0&&measured.ticks==0);
 CHECK(frameDuration(pack,assets::Walk,0)==11);
 pack.richSprites=false;CHECK(frameDuration(pack,assets::Walk,0)==5);
 pack.richSprites=true;p.grounded=false;p.vx=unit;p.vy=-unit;a.advance(p,pack,p.x,false,false);CHECK(a.state==assets::Rise);p.vy=unit;p.knocked253=true;a.advance(p,pack,p.x,false,true);CHECK(selected(pack,p,a,true,true)==27);for(int i=0;i<10;++i)a.advance(p,pack,p.x,false,false);CHECK(selected(pack,p,a,true,true)==27);
 p.knocked253=false;CHECK(selected(pack,p,a,true,true)==25);p.vy=0;CHECK(selected(pack,p,a,true,true)==24);
 p.grounded=true;p.recovery=60;a.advance(p,pack,p.x,true,false);CHECK(selected(pack,p,a,true,true)==26);p.recovery=12;a.advance(p,pack,p.x,false,false);CHECK(selected(pack,p,a,true,true)==26);p.recovery=1;CHECK(selected(pack,p,a,true,true)==26);
 {Player q{};q.x=200*unit+75;q.y=100*unit+99;q.grounded=false;q.vy=-unit;AnimationPlayer v{};
   v.advance(q,pack,q.x,false,false);auto first=presentation(q,v,2);CHECK(first.x==q.x&&first.y==q.y);
   q.x+=350;q.y-=500;v.advance(q,pack,q.x-350,false,false);
   auto exact=presentation(q,v,0),snap=presentation(q,v,1),held=presentation(q,v,2);
   CHECK(exact.x==q.x&&exact.y==q.y&&snap.x%unit==0&&snap.y%unit==0);
   CHECK(held.x==first.x&&held.y==first.y);
   q.y+=roomHeight*unit;v.advance(q,pack,q.x,false,false);q.y+=roomHeight*unit;v.advance(q,pack,q.x,false,false);
   CHECK(presentation(q,v,2).y==q.y);
   q.grounded=true;CHECK(presentation(q,v,2).y==q.y);}
 // Independent source-space truncation cases, including clipped negative edges.
 CHECK(spriteOrigin(9*unit+75,26*unit+99,24,48,true).x==-14*unit);
 CHECK(spriteOrigin(9*unit+75,26*unit+99,24,48,true).y==-21*unit);
 CHECK(spriteOrigin(9*unit+75,26*unit+99,24,48,false).x==-15*unit+75);
 for(int y=-48*unit;y<360*unit;y+=37){
   const auto g=spriteOrigin(240*unit+91,y+48*unit,24,48,true);
   CHECK(g.x==216*unit&&g.y==(y/unit)*unit);
 }
 JumpGate g;g.arm(false);CHECK(!g.filter(true)&&!g.filter(true)&&!g.filter(false)&&g.filter(true));g.arm(true);CHECK(g.filter(true));
 std::array<uint64_t,45> rows{};rows[43]=rows[44]=(uint64_t(1)<<60)-1;World w{rows.data(),1,{358,66,2560,2560,12,36,896,0,1,62,128}};w.controlProfile11=true;Player spawn;spawn.x=200*unit;spawn.y=344*unit-bodyHeight;spawn.grounded=true;
 // Both physical buttons must produce the same complete physics trajectory,
 // including overlapping holds and release of one button while the other remains down.
 for(bool circle:{false,true}){
  game_settings::Config cfg;cfg.dualJump=true;cfg.circleJump=circle;
  const unsigned alias=circle?8u:2u;
  constexpr unsigned buttons[]={1,2,4,8};
  const auto held=[&](unsigned raw){return bool(cfg.mapButtons(raw,buttons)&buttons[0]);};
  JumpGate gate;gate.arm(false);
  CHECK(!gate.filter(held(alias))&&!gate.filter(held(1u|alias))&&!gate.filter(held(1)));
  CHECK(!gate.filter(held(0))&&gate.filter(held(alias)));
  for(int duration=1;duration<=36;++duration){
   Player reference=spawn,alternate=spawn;
   for(int tick=0;tick<240;++tick){
    const unsigned physical=tick>=duration?0u:tick%3==0?1u:tick%3==1?(1u|alias):alias;
    step(reference,{false,true,tick<duration},w);
    step(alternate,{false,true,held(physical)},w);
    CHECK(reference.x==alternate.x&&reference.y==alternate.y&&
          reference.vx==alternate.vx&&reference.vy==alternate.vy&&
          reference.charge==alternate.charge&&reference.grounded==alternate.grounded&&
          reference.recovery==alternate.recovery);
   }
  }
 }
 for(int c=1;c<36;++c){p=spawn;for(int i=0;i<c;++i){step(p,{false,false,true},w);CHECK(p.grounded&&p.charge==i+1);}step(p,{},w);CHECK(!p.grounded&&p.charge==0);CHECK(p.y==spawn.y-referenceLaunchY(c));}
 p=spawn;for(int i=0;i<36;++i)step(p,{false,false,true},w);CHECK(!p.grounded&&p.y==spawn.y-referenceLaunchY(36));
 p=spawn;step(p,{false,true,false},w);CHECK(p.x==spawn.x+384);
 // Independent checks against observed PC displacements, not just the helper.
 for(int c=1;c<=36;++c){p=spawn;for(int i=0;i<c;++i)step(p,{false,false,true},w);if(p.grounded)step(p,{},w);
   const double expected=17.0/70.0*(1+std::min(c,35));
   CHECK(std::abs(double(spawn.y-p.y)/unit-expected)<=0.5/unit+1e-8);
   CHECK(std::abs(double(p.vy)/unit-(-expected+18.0/70.0))<0.004);
   if(c>=35){while(p.vy<0)step(p,{},w);CHECK(std::abs(double(spawn.y-p.y)/unit-153.0)<1.0);}
 }
 p=spawn;int launches=0;for(int t=0;t<3600;++t){auto old=p;step(p,{false,false,bool(t%2)},w);CHECK(validBody(w,p));if(old.grounded&&!p.grounded){++launches;CHECK(old.charge>0&&!p.charge);}}CHECK(launches>10);printf("35 release durations, 36-tick auto-launch, %d launches during 3600 spam ticks; idle/walk/recovery and menu gate pass\n",launches);
}
