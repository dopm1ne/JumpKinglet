#pragma once
#include "run_statistics.hpp"
#include "save_io.hpp"
namespace session10 {
struct Store {
 using Rec=std::array<uint32_t,17>;
 uint32_t key=0,seq=0;int slot=-1;char prefix[80]{};bool blocked=false,recovered=false;
 unsigned damaged=0;
 static uint32_t checksum(const Rec& r){uint32_t h=2166136261u;for(size_t i=0;i+1<r.size();++i)h=session09::hashWord(h,r[i]);return h;}
 void path(char* p,size_t n,int i) const{std::snprintf(p,n,"%s-%c.sav",prefix,'a'+i);}
 static bool valid(const platformer::World& w,const platformer::Player& p){using namespace platformer;return p.x>=0&&p.x<=roomWidth*unit-width253(w)&&p.y>=0&&p.y<=w.roomCount*roomHeight*unit-height253(w)&&p.vx>=-32*unit&&p.vx<=32*unit&&p.vy>=-32*unit&&p.vy<=32*unit&&p.charge>=0&&p.charge<=w.physics.chargeFrames&&p.recovery>=0&&p.recovery<=600;}
 bool load(int campaign,const platformer::World& w,const platformer::Player& spawn,platformer::Player& p,session09::Stats& s,int profile=0){
  if(profile<0||profile>2)return false;
  key=session09::fingerprint(w,spawn);seq=0;slot=-1;s={};blocked=recovered=false;damaged=0;
  if(profile==0)std::snprintf(prefix,sizeof(prefix),"jk10-%d-%08x",campaign,unsigned(key));
  else std::snprintf(prefix,sizeof(prefix),"jk15-p%d-%d-%08x",profile+1,campaign,unsigned(key));
  for(int i=0;i<2;++i){char name[96];path(name,sizeof(name),i);Rec r{};auto status=safe14::readRecord(name,r);if(status==safe14::Missing)continue;
   if(status!=safe14::Valid||r[0]!=0x30314b4a||r[1]!=key||r.back()!=checksum(r)||r[9]>1||r[13]>100||r[15]>511){damaged|=1u<<i;continue;}
   platformer::Player candidate=spawn;candidate.x=int32_t(r[3]);candidate.y=int32_t(r[4]);candidate.vx=int32_t(r[5]);candidate.vy=int32_t(r[6]);candidate.charge=int32_t(r[7]);candidate.recovery=int32_t(r[8]);candidate.grounded=bool(r[9]);
   if(!valid(w,candidate)||!platformer::validBody(w,candidate)){damaged|=1u<<i;continue;}if(slot>=0&&!safe14::newer(r[2],seq))continue;
   slot=i;seq=r[2];p=candidate;s={r[10],r[11],r[12],r[13],r[14],r[15]};}
  if(slot>=0){recovered=damaged!=0;return true;}
  // Do not silently fall back or overwrite damaged current saves.
  if(damaged){blocked=true;return false;}
  if(profile!=0)return false;
  session09::Store old;if(old.load(campaign,w,spawn,p,s))return true;
  // Detect damaged legacy saves too, rather than overwrite the user's progress with a fresh run.
  for(int i=0;i<2;++i){char name[96];old.path(name,sizeof(name),i);session09::Store::Rec r{};if(safe14::readRecord(name,r)!=safe14::Missing)blocked=true;}
  return false;
 }
 bool save(const platformer::World& w,const platformer::Player& p,const session09::Stats& s){if(blocked||!valid(w,p)||!platformer::validBody(w,p)||s.best>100||s.inventory>511)return false;
  Rec r{0x30314b4a,key,seq+1,uint32_t(p.x),uint32_t(p.y),uint32_t(p.vx),uint32_t(p.vy),uint32_t(p.charge),uint32_t(p.recovery),uint32_t(p.grounded),s.ticks,s.jumps,s.falls,s.best,s.awards,s.inventory,0};r.back()=checksum(r);
  int next=slot==0?1:0;char name[96];path(name,sizeof(name),next);
  const unsigned bit=1u<<next;
  if(damaged&bit){
   if(!safe14::preserveDamagedRecord(name))return false;
   damaged&=~bit;
  }
  if(!safe14::writeRecord(name,r))return false;
  seq=r[2];slot=next;return true;
 }
};
}
