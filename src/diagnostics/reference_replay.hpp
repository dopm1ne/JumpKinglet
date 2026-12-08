#pragma once
#include "simulation.hpp"
#include "reference_physics.hpp"
#include "performance_probe.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
namespace replay253 {
using namespace platformer;
constexpr int rows=43*roomRows, count=7;
struct Header {char magic[4];uint32_t rows,cases,blocks;};
struct Case {char name[48];uint32_t mode;int32_t hold,dir;uint32_t n;};
struct State {int32_t x,y,vx,vy,flags;};
struct Tick {State before,after;int32_t keys,wind,material,tick;};
static_assert(sizeof(Header)==16&&sizeof(Case)==64&&sizeof(Tick)==56);
// All original observations use Q8 positions/velocities. Bound inputs
// before arithmetic and simulation; malformed records are not failed physics.
inline bool validState(const State& s){
 constexpr int pos=1<<25,vel=1<<20;
 return s.x>=-pos&&s.x<=pos&&s.y>=-pos&&s.y<=pos&&
     s.vx>=-vel&&s.vx<=vel&&s.vy>=-vel&&s.vy<=vel&&s.flags>=0&&s.flags<=3;
}
inline bool validTick(const Tick& t){
 return validState(t.before)&&validState(t.after)&&t.keys>=0&&t.keys<=7&&
     t.wind>=-(1<<16)&&t.wind<=(1<<16)&&t.tick>=0;
}
inline bool validCaseName(const char (&name)[48]){
 if(!name[0]||!std::memchr(name,0,sizeof name))return false;
 for(const char* p=name;*p;++p){
  const char c=*p;
  if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;
 }
 return true;
}
inline bool read(FILE* f,void* data,size_t bytes){return std::fread(data,1,bytes,f)==bytes;}
inline bool header(FILE* f, Header& h,Terrain12& reference){
 if(!read(f,&h,sizeof h)||std::memcmp(h.magic,"JK53",4)||h.rows!=rows||h.cases>200||!h.cases)return false;
 for(auto& m:reference.rows)m.fill(0);
 reference.windRoom.fill(false);
 for(int k=0;k<count;++k)if(!read(f,reference.rows[k].data(),rows*sizeof(uint64_t)))return false;
 uint8_t wind[43];if(!read(f,wind,sizeof wind))return false;for(int i=0;i<43;++i)reference.windRoom[i]=wind[i]!=0;return true;
}
// Verify an already published reference without modifying the live terrain.
inline bool headerMatches(FILE* f,Header& h,const Terrain12& reference){
 if(!read(f,&h,sizeof h)||std::memcmp(h.magic,"JK53",4)||h.rows!=rows||h.cases>200||!h.cases)return false;
 uint64_t chunk[64];
 for(int k=0;k<count;++k)for(int r=0;r<rows;r+=64){
  const auto n=static_cast<size_t>(std::min(64,rows-r));
  if(!read(f,chunk,n*sizeof(uint64_t))||std::memcmp(chunk,reference.rows[k].data()+r,n*sizeof(uint64_t)))return false;
 }
 uint8_t wind[43];if(!read(f,wind,sizeof wind))return false;
 for(int i=0;i<43;++i)if((wind[i]!=0)!=reference.windRoom[i])return false;
 return true;
}
inline int bits(uint64_t x){int n=0;while(x){x&=x-1;++n;}return n;}
inline void geometry(FILE* f,const Terrain12& pc,const Terrain12& psp){
 std::fprintf(f,"screen,material,pc_cells,psp_cells,missing,extra\n");
 for(int r=0;r<43;++r)for(int k=0;k<count;++k){int a=0,b=0,missing=0,extra=0;for(int i=r*roomRows;i<(r+1)*roomRows;++i){auto x=pc.rows[k][i],y=psp.rows[k][i];a+=bits(x);b+=bits(y);missing+=bits(x&~y);extra+=bits(y&~x);}std::fprintf(f,"%d,%d,%d,%d,%d,%d\n",43-r,k,a,b,missing,extra);}
}
inline bool support254(FILE* f,const World& candidate){
 std::fprintf(f,"screen,status,x,y\n");bool all=true;
 for(int room=candidate.roomCount-1;room>=0;--room){Player p{};bool ok=perf212::spawn(candidate,room,p);all&=ok;std::fprintf(f,"%d,%s,%d,%d\n",candidate.roomCount-room,ok?"supported":"no_supported_spawn",p.x,p.y);}
 return all;
}
inline Player seed(const State& s,bool candidate){Player p{};p.x=s.x+(candidate?0:unit);p.y=s.y+(candidate?0:2*unit);p.vx=s.vx;p.vy=s.vy;p.grounded=s.flags&1;p.knocked253=s.flags&2;return p;}
inline Input input(int k){return {bool(k&1),bool(k&2),bool(k&4)};}
inline Input direction(int d,bool jump){return {d<0,d>0,jump};}
// Used for controlled jump sequences only: start with recorded take-off position,
// drive actual held input through the engine, then align the first moving tick.
inline bool charge(Player& p,const Case& c,World& w){
 p.grounded=true;p.vx=p.vy=p.charge=0;
 if(!validBody(w,p))return false;
 for(int i=0;i<c.hold;++i){w.tick12=unsigned(i);step(p,direction(c.dir,true),w);if(!p.grounded)return true;}
 step(p,direction(c.dir,false),w);return !p.grounded;
}
struct Metrics {unsigned n=0,invalid=0,groundDiff=0,knockDiff=0,invalidSeeds=0;int maxPos=0,maxVel=0;long long sum=0;bool launch=false;};
inline void compare(Metrics& m,const Player& p,const Tick& t,bool candidate,const World& w,FILE* trace,const Case& c,unsigned i){
 const int x=p.x-(candidate?0:unit),y=p.y-(candidate?0:2*unit);int dx=x-t.after.x,dy=y-t.after.y,dvx=p.vx-t.after.vx,dvy=p.vy-t.after.vy;
 const int pe=std::max(std::abs(dx),std::abs(dy)),ve=std::max(std::abs(dvx),std::abs(dvy));++m.n;m.maxPos=std::max(m.maxPos,pe);m.maxVel=std::max(m.maxVel,ve);m.sum+=pe;
 bool valid=validBody(w,p);m.invalid+=!valid;m.groundDiff+=p.grounded!=bool(t.after.flags&1);m.knockDiff+=(candidate?p.knocked253:p.recovery>0)!=bool(t.after.flags&2);
 if(trace)std::fprintf(trace,"%s,%s,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",c.name,candidate?"candidate":"baseline",i,int(t.tick),x,y,p.vx,p.vy,int(t.after.x),int(t.after.y),int(t.after.vx),int(t.after.vy),dx,dy,dvx,dvy,int(p.grounded),int(t.after.flags),int(valid),int(t.material));
}
inline bool suite(FILE* f,const Header& h,const World& actual, const World& candidateWorld,FILE* report,FILE* trace,bool(*cancel)()=nullptr,void(*progress)(unsigned,unsigned)=nullptr){
 std::fprintf(report,"case,kind,arm,expected_ticks,compared_ticks,max_pos_q8,max_vel_q8,mean_pos_q8,invalid,ground_diff,knock_diff,launch,classification,invalid_seeds\n");
 if(trace)std::fprintf(trace,"case,arm,index,pc_tick,x,y,vx,vy,ref_x,ref_y,ref_vx,ref_vy,dx,dy,dvx,dvy,ground,ref_flags,valid,material\n");
 Tick ticks[180];
 for(unsigned j=0;j<h.cases;++j){if(cancel&&cancel())return false;Case c{};if(!read(f,&c,sizeof c)||!validCaseName(c.name)||c.mode>1||c.n==0||c.n>180||c.hold<0||c.hold>36||c.dir<-1||c.dir>1||!read(f,ticks,c.n*sizeof(Tick)))return false;
  for(unsigned i=0;i<c.n;++i)if(!validTick(ticks[i]))return false;
  for(bool candidate:{false,true}){World w=candidate?candidateWorld:actual;w.controlProfile11=true;w.parity253=candidate;w.slopeFidelity022=candidate;w.bodyOnly253=c.mode==1;Metrics m{};Player p=seed(ticks[0].before,candidate);
   if(c.mode==0){m.launch=charge(p,c,w);if(m.launch){compare(m,p,ticks[0],candidate,w,trace,c,0);for(unsigned i=1;i<c.n;++i){w.tick12=i;w.windOverride253=ticks[i].wind;step(p,input(ticks[i].keys),w);compare(m,p,ticks[i],candidate,w,trace,c,i);}}}
   else for(unsigned i=0;i<c.n;++i){p=seed(ticks[i].before,candidate);if(!validBody(w,p)){++m.invalidSeeds;continue;}w.tick12=unsigned(ticks[i].tick);w.windOverride253=ticks[i].wind;step(p,input(ticks[i].keys),w);compare(m,p,ticks[i],candidate,w,trace,c,i);}
   // Proposed tolerance <=0.25 px, <=0.04 px/tick. Not a release certificate.
   const char* status=m.invalid||m.groundDiff||m.knockDiff||m.maxPos>64||m.maxVel>10?"different":m.n!=c.n?"blocked_or_partial":"within_tolerance";
   std::fprintf(report,"%s,%s,%s,%u,%u,%d,%d,%lld,%u,%u,%u,%u,%s,%u\n",c.name,c.mode?"independent_body":"jump_input",candidate?"candidate":"baseline",unsigned(c.n),m.n,m.maxPos,m.maxVel,m.n?m.sum/m.n:0,m.invalid,m.groundDiff,m.knockDiff,unsigned(m.launch),status,m.invalidSeeds);
  }
  // Bound loss of evidence and stop on the first failed output. This path
  // is deliberately outside frame-timing measurements.
  const bool reportOk=std::fflush(report)==0&&std::ferror(report)==0;
  const bool traceOk=!trace||(std::fflush(trace)==0&&std::ferror(trace)==0);
  if(!reportOk||!traceOk)return false;
  if(progress&&(j%5==0||j+1==h.cases))progress(j+1,h.cases);
 }
 return std::ferror(report)==0&&(!trace||std::ferror(trace)==0);
}
}
