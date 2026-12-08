#pragma once
#include "simulation.hpp"
#include "performance_probe.hpp"
#include <array>
#include <cstdint>
namespace perf230 {
// An entirely transparent half is a no-op under the existing alpha test.
// Swizzling changes address order, not the set of texels; no unswizzle required.
inline unsigned emptyHalves(const uint16_t* p){
    unsigned mask=0; constexpr unsigned lengths[]{512*256,512*128};
    for(unsigned k=0;k<2;++k){bool empty=true;for(unsigned i=0;i<lengths[k];++i)if(p[i]&0xf000){empty=false;break;}
        if(empty)mask|=1u<<k;
        p+=lengths[k];}
    return mask;
}
inline uint32_t mix(uint32_t h,uint32_t n){for(unsigned i=0;i<4;++i){h=(h^(n&255u))*16777619u;n>>=8;}return h;}
inline uint32_t mixPlayer(uint32_t h,const platformer::Player& p){
    for(int n:{p.x,p.y,p.vx,p.vy,p.charge,p.recovery,int(p.grounded),int(p.jumpDirectionHistory),int(p.jumpWasHeld),int(p.jumpAvailable)})h=mix(h,uint32_t(n));
    return h;
}
struct Samples {
    std::array<std::array<uint32_t,perf212::samples>,5> data{};unsigned count=0;
    void add(uint32_t physics,uint32_t anim,uint32_t prep,uint32_t scene,uint32_t post){
        if(count>=perf212::samples)return;
        const uint32_t v[]{physics,anim,prep,scene,post};for(unsigned i=0;i<5;++i)data[i][count]=v[i];++count;
    }
    uint32_t q(unsigned i,unsigned pct)const{return i<5?perf212::Window::quantile(data[i],count,pct):0;}
};
}
