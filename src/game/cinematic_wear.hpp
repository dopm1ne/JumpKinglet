#pragma once

#include "cinematic_actor_preview.hpp"
#include <cstddef>
#include <cstdint>

namespace cinematic_wear {
namespace actor = cinematic257::preview;
constexpr unsigned width = 256, height = 512;
constexpr unsigned cap = 1, shoes = 2, all = cap | shoes;
constexpr uint32_t magic = 0x3139574a; // JW91
struct Pose { uint16_t u,v,w,h,dx,dy; };
struct alignas(64) Data {
    uint32_t magic,version,actorChecksum,checksum,poses,draws,width,height;
    uint8_t reserved[32];
    uint32_t atlas[cinematic_wear::width*cinematic_wear::height];
    Pose pose[2][actor::poseCount];
    uint8_t flags[actor::drawCount];
};
static_assert(sizeof(Pose)==12 && offsetof(Data,atlas)==64);
static_assert(sizeof(Data)==537664);
inline bool present(const Pose& p) { return p.w && p.h; }
inline uint32_t checksum(const Data& d) {
    uint32_t h=2166136261u;
    const auto* p=reinterpret_cast<const uint8_t*>(&d);
    for(std::size_t i=64;i<sizeof(Data);++i)h=(h^p[i])*16777619u;
    return h;
}
inline bool valid(const Data& d) {
    if(d.magic!=magic||d.version!=1||d.poses!=actor::poseCount||
       d.draws!=actor::drawCount||d.width!=width||d.height!=height||
       checksum(d)!=d.checksum)return false;
    for(const auto& group:d.pose)for(const auto& p:group){
        if(!present(p)){
            if(p.u||p.v||p.w||p.h||p.dx||p.dy)return false;
            continue;
        }
        if(unsigned(p.u)+p.w>width||unsigned(p.v)+p.h>height||
           unsigned(p.dx)+p.w>64||unsigned(p.dy)+p.h>64)return false;
    }
    unsigned seen=0;
    for(uint8_t flag:d.flags){if(flag&~all)return false;seen|=flag;}
    return seen==all;
}
// Base atlas already passed validation. Require identical pose order and
// crops inside the corresponding base pose before publishing a pointer.
inline bool matches(const Data& d,const actor::Data& a) {
    if(d.actorChecksum!=a.checksum)return false;
    for(unsigned i=0;i<actor::drawCount;++i){
        const unsigned k=a.draw[i].pose;
        if(k>=actor::poseCount)return false;
        for(unsigned j=0;j<2;++j)if(d.flags[i]&(1u<<j)){
            const auto& p=d.pose[j][k];const auto& b=a.pose[k];
            if(!present(p)||unsigned(p.dx)+p.w>b.w||unsigned(p.dy)+p.h>b.h)return false;
        }
    }
    return true;
}
inline unsigned layers(unsigned equipped,uint8_t drawFlags) {return equipped&drawFlags&all;}
} // namespace cinematic_wear
