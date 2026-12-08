#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <climits>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdarg>
#ifndef JUMPKINGLET_VERSION
#define JUMPKINGLET_VERSION "host-test"
#endif
// No allocation, I/O, or sorting while recording. Time values in microseconds.
struct Hardware16 {
 struct Metric { uint64_t sum=0; uint32_t max=0; std::array<uint32_t,65> bins{}; void add(uint32_t v){sum+=v;max=std::max(max,v);++bins[std::min<unsigned>(64,v/1000)];} };
 struct Room {uint32_t frames=0, misses=0, loadMax=0;};
 Metric frame{},cpu{},ge{},present{},load{};std::array<Room,64> rooms{};
 uint64_t prev=0; uint32_t prevV=0,frames=0,missed=0,dropped=0,loadCount=0,freeMin=UINT32_MAX,blockMin=UINT32_MAX,guMax=0,clockMin=UINT32_MAX,clockMax=0,transitions=0,saveErrors=0,powerEvents=0,cacheHits=0,cacheMisses=0,prefetches=0;
 uint32_t scrollSlots=0,scrollFrames=0,scrollFallbackFrames=0,scrollMotionFrames=0,scrollStalls=0,scrollLoadMax=0;
 uint32_t baseHits=0,baseMisses=0,basePrefetch=0,baseSaveErrors=0;
 int priorRoom=-1,batteryFirst=-1,batteryLast=-1,tempMax=-1,voltFirst=-1,voltLast=-1,onlineFirst=-1,onlineLast=-1,campaign=0,profile=0; bool practice=false,active=false,pending=false;int status=0;uint32_t sampleCount=0;
 void begin(int c,int p,bool pr){*this={};campaign=c;profile=p;practice=pr;active=true;}
 void gap(){prev=0;priorRoom=-1;}
 void sample(uint64_t now,uint32_t v,uint32_t c,uint32_t g,uint32_t wait,uint32_t bytes,uint32_t room,uint32_t loadUs,bool miss,uint32_t drop){if(!active)return; if(room<rooms.size()){if(priorRoom>=0&&priorRoom!=int(room))++transitions;priorRoom=int(room);++rooms[room].frames;if(miss){++rooms[room].misses;rooms[room].loadMax=std::max(rooms[room].loadMax,loadUs);}}if(miss){++loadCount;load.add(loadUs);}dropped+=drop;guMax=std::max(guMax,bytes); if(prev&&now>prev){auto gap=now-prev;frame.add(uint32_t(std::min<uint64_t>(UINT32_MAX,gap)));cpu.add(c);ge.add(g);present.add(wait);++frames;auto n=v-prevV;if(n>1)missed+=n-1;}prev=now;prevV=v;}
 void power(int battery,int temp,int volt,int online,uint32_t free,uint32_t block,uint32_t clock){if(!active)return;if(!sampleCount){batteryFirst=battery;voltFirst=volt;onlineFirst=online;}batteryLast=battery;voltLast=volt;onlineLast=online;tempMax=std::max(tempMax,temp);freeMin=std::min(freeMin,free);blockMin=std::min(blockMin,block);if(clock){clockMin=std::min(clockMin,clock);clockMax=std::max(clockMax,clock);}++sampleCount;}
 void stop(){active=false;pending=true;status=0;}
 // Direct descriptor output: no fdopen dependency on PSP newlib.
 static bool writeFormat(int fd, const char* format, ...) __attribute__((format(printf,2,3))) {
  char buffer[2048]; va_list args; va_start(args,format);
  const int length=std::vsnprintf(buffer,sizeof(buffer),format,args); va_end(args);
  if(length<0 || static_cast<size_t>(length)>=sizeof(buffer))return false;
  size_t done=0; while(done<static_cast<size_t>(length)){
   const auto n=write(fd,buffer+done,static_cast<size_t>(length)-done);
   if(n<0 && errno==EINTR)continue;
   if(n<=0)return false;
   done+=static_cast<size_t>(n);
  } return true;
 }
 bool exportFile(const char* path){if(!pending)return false;char name[96];int fd=-1;for(unsigned i=0;i<1000;++i){if(i==0)std::snprintf(name,sizeof(name),"%s",path);else std::snprintf(name,sizeof(name),"jk-hardware19-%03u.csv",i);fd=open(name,O_WRONLY|O_CREAT|O_EXCL,0666);if(fd>=0||errno!=EEXIST)break;}if(fd<0){status=-1;return false;}bool ok=true;
 ok=writeFormat(fd,"metric,value\nversion,%s\ncampaign,%d\nprofile,%d\npractice,%d\nframes,%u\nmissed_vblanks,%u\ndropped_ticks,%u\ntransitions,%u\ndemand_miss_count,%u\ncache_hits,%u\ncache_misses,%u\nprefetches,%u\nsave_error_frames,%u\npower_event_batches,%u\ngu_max_bytes,%u\npower_samples,%u\nfree_min_kib,%u\nlargest_min_kib,%u\ncpu_min_mhz,%u\ncpu_max_mhz,%u\nbattery_start_pct,%d\nbattery_end_pct,%d\nbattery_temp_max_c,%d\nbattery_start_mv,%d\nbattery_end_mv,%d\nexternal_power_start,%d\nexternal_power_end,%d\n",JUMPKINGLET_VERSION,campaign,profile+1,int(practice),unsigned(frames),unsigned(missed),unsigned(dropped),unsigned(transitions),unsigned(loadCount),unsigned(cacheHits),unsigned(cacheMisses),unsigned(prefetches),unsigned(saveErrors),unsigned(powerEvents),unsigned(guMax),unsigned(sampleCount),unsigned(freeMin==UINT32_MAX?0:freeMin),unsigned(blockMin==UINT32_MAX?0:blockMin),unsigned(clockMin==UINT32_MAX?0:clockMin),unsigned(clockMax),batteryFirst,batteryLast,tempMax,voltFirst,voltLast,onlineFirst,onlineLast)&&ok;
 ok=writeFormat(fd,"parallax_cache_slots,%u\nparallax_frames,%u\nparallax_fallback_frames,%u\nparallax_motion_frames,%u\nparallax_stalls,%u\nparallax_stall_max_us,%u\n",unsigned(scrollSlots),unsigned(scrollFrames),unsigned(scrollFallbackFrames),unsigned(scrollMotionFrames),unsigned(scrollStalls),unsigned(scrollLoadMax))&&ok;
 auto emit=[&](const char* name,const Metric& m,uint32_t n){ok=writeFormat(fd,"%s_count,%u\n%s_total_us,%llu\n%s_max_us,%u\n",name,unsigned(n),name,(unsigned long long)m.sum,name,unsigned(m.max))&&ok;for(unsigned i=0;i<m.bins.size();++i)if(m.bins[i])ok=writeFormat(fd,"%s_bin_%u_ms,%u\n",name,i,unsigned(m.bins[i]))&&ok;};emit("frame",frame,frames);emit("cpu_submit",cpu,frames);emit("ge_wait",ge,frames);emit("present_wait",present,frames);emit("demand_stall",load,loadCount);for(unsigned i=0;i<rooms.size();++i)if(rooms[i].frames)ok=writeFormat(fd,"room_%u_frames,%u\nroom_%u_demand_misses,%u\nroom_%u_stall_max_us,%u\n",i,unsigned(rooms[i].frames),i,unsigned(rooms[i].misses),i,unsigned(rooms[i].loadMax))&&ok;
 if(close(fd)!=0){ok=false;}
 if(!ok){unlink(name);}
 status=ok?1:-1;pending=!ok;return ok;}
};
