#pragma once
#include "simulation.hpp"
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
namespace session09 {
struct Stats { uint32_t ticks=0,jumps=0,falls=0,best=0,awards=0,inventory=0; };
inline uint32_t hashWord(uint32_t h,uint32_t v){for(int i=0;i<4;++i){h=(h^(v&255))*16777619u;v>>=8;}return h;}
inline uint32_t fingerprint(const platformer::World& w,const platformer::Player& spawn){uint32_t h=2166136261u;h=hashWord(h,w.roomCount);h=hashWord(h,spawn.x);h=hashWord(h,spawn.y);for(int i=0;i<w.roomCount*platformer::roomRows;++i){auto v=w.rows[i];h=hashWord(hashWord(h,uint32_t(v)),uint32_t(v>>32));}return h;}
inline int percent(const platformer::Player& p,const platformer::Player& spawn){return spawn.y>0?int(std::clamp<int64_t>(int64_t(spawn.y-p.y)*100/spawn.y,0,100)):0;}
inline void update(Stats& s,const platformer::Player& old,const platformer::Player& p,const platformer::Player& spawn){if(s.ticks!=UINT32_MAX)++s.ticks;if(old.grounded&&!p.grounded&&p.vy<0&&s.jumps!=UINT32_MAX)++s.jumps;if(!old.grounded&&p.grounded&&p.recovery>0&&s.falls!=UINT32_MAX)++s.falls;s.best=std::max(s.best,uint32_t(percent(p,spawn)));if(s.jumps>=100)s.awards|=1;if(s.falls>=100)s.awards|=2;if(s.best>=50)s.awards|=4;}
struct Store {
 using Rec=std::array<uint32_t,12>;
 uint32_t key=0,seq=0;int slot=-1;char prefix[80]{};
 static uint32_t checksum(const Rec& r){uint32_t h=2166136261u;for(size_t i=0;i+1<r.size();++i)h=hashWord(h,r[i]);return h;}
 void path(char* p,size_t n,int i) const{std::snprintf(p,n,"%s-%c.sav",prefix,'a'+i);}
 bool load(int campaign,const platformer::World& w,const platformer::Player& spawn,platformer::Player& p,Stats& s){key=fingerprint(w,spawn);seq=0;slot=-1;s={};std::snprintf(prefix,sizeof(prefix),"jk09-%d-%08x",campaign,unsigned(key));for(int i=0;i<2;++i){char name[96];path(name,sizeof(name),i);int fd=open(name,O_RDONLY);if(fd<0)continue;Rec r{};char extra;bool ok=read(fd,r.data(),sizeof(r))==sizeof(r)&&read(fd,&extra,1)==0;close(fd);if(!ok||r[0]!=0x39304b4a||r[1]!=key||r.back()!=checksum(r)||r[4]>=uint32_t(w.roomCount*platformer::roomHeight)||r[3]>=uint32_t(platformer::roomWidth)||r[8]>100||!platformer::validSpawn(w,int(r[3]),int(r[4])))continue;uint32_t delta=r[2]-seq;if(slot>=0&&(!delta||delta>=0x80000000u))continue;slot=i;seq=r[2];p=spawn;p.x=int(r[3])*platformer::unit;p.y=int(r[4])*platformer::unit;s={r[5],r[6],r[7],r[8],r[9]};}return slot>=0;}
 bool save(const platformer::World& w,int x,int y,const Stats& s){if(!platformer::validSpawn(w,x,y))return false;Rec r{0x39304b4a,key,seq+1,uint32_t(x),uint32_t(y),s.ticks,s.jumps,s.falls,s.best,s.awards,0,0};r.back()=checksum(r);int next=slot==0?1:0;char name[96];path(name,sizeof(name),next);int fd=open(name,O_WRONLY|O_CREAT|O_TRUNC,0666);if(fd<0)return false;bool ok=write(fd,r.data(),sizeof(r))==sizeof(r);bool closed=close(fd)==0;if(ok&&closed){seq=r[2];slot=next;return true;}return false;}
};
inline void fly(platformer::Player& p,const platformer::World& w,int dx,int dy,bool fast,bool top){using namespace platformer;int speed=(fast?16:4)*unit;p.x=std::clamp(p.x+dx*speed,0,roomWidth*unit-width253(w));p.y=top?0:std::clamp(p.y+dy*speed,0,w.roomCount*roomHeight*unit-height253(w));p.vx=p.vy=p.charge=p.recovery=0;p.grounded=false;}
}
