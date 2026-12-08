#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include "simulation.hpp"
#include "vram_pages.hpp"
namespace perf212 {
// Only modes with an explicit meaning. Default remains baseline until A/B validation.
constexpr unsigned modes[]{0,1,3,7};
constexpr unsigned warmup=12, samples=120;
constexpr size_t frameBytes=render_cache::frameBytes, reserved=render_cache::reserved,
                 pageBytes=render_cache::pageBytes, pages=render_cache::pages;
constexpr bool fitsVram(size_t bytes){return render_cache::fitsVram(bytes);}
constexpr bool validMode(unsigned m){return m==0||m==1||m==3||m==7;}
constexpr unsigned percent(unsigned done,unsigned total){return total?unsigned(uint64_t(std::min(done,total))*100/total):0;}
struct Window {
 std::array<uint32_t,samples> frame{}, ge{}, cpu{};
 unsigned count=0,missed=0, resets=0; uint64_t total=0; uint32_t peak=0;
 void add(uint32_t dt,uint32_t g,uint32_t c,uint32_t vb){if(count>=samples)return;frame[count]=dt;ge[count]=g;cpu[count]=c;++count;total+=dt;peak=std::max(peak,dt);if(vb>1)missed+=vb-1;}
 static uint32_t quantile(std::array<uint32_t,samples> a,unsigned n,unsigned q){if(!n)return 0;n=std::min(n,samples);q=std::clamp(q,1u,100u);std::sort(a.begin(),a.begin()+n);return a[(n*q+99)/100-1];}
 uint32_t p95()const{return quantile(frame,count,95);} uint32_t p99()const{return quantile(frame,count,99);}
};
// Find real supported points, not a guessed y coordinate. Search central positions first.
inline bool spawn(const platformer::World& w,int room,platformer::Player& p){using namespace platformer;if(room<0||room>=w.roomCount)return false;
 for(int d=0;d<=roomWidth/2;d+=8){
  for(int sign:{1,-1}){
   const int x=roomWidth/2-bodyWidth/unit/2+d*sign;
   if(x<0||x>roomWidth-bodyWidth/unit)continue;
   for(int y=roomHeight-bodyHeight/unit;y>=0;--y){
    const int yy=room*roomHeight+y;
    if(validSpawn(w,x,yy)){p={};p.x=x*unit;p.y=yy*unit;return roomOf(p)==room;}
   }
  }
 }
 return false;
}
inline platformer::Input input(unsigned tick){unsigned t=tick%120;return {t>=60&&t<100,t<40,(t>=20&&t<36)||(t>=80&&t<100)};}
}
