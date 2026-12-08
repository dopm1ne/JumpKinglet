#pragma once
#include <cstdint>
#include <cstddef>

namespace cinematic257 {
namespace preview {
constexpr unsigned firstTick=3,frameCount=5338,drawCount=11740,poseCount=63;
constexpr unsigned width=256,height=512,magic=0x3732414a;
struct Pose {uint16_t u,v,w,h;};
struct Draw {int16_t xQ4,yQ4;uint16_t pose;};
struct alignas(64) Data {
    uint32_t magic,version,frames,draws,poses,checksum;
    uint8_t reserved[40];
    uint32_t atlas[width*height];
    Pose pose[poseCount];
    uint16_t offset[frameCount+1];
    Draw draw[drawCount];
};
static_assert(sizeof(Pose)==8&&sizeof(Draw)==6);
static_assert(offsetof(Data,atlas)==64&&sizeof(Data)==606016);
inline bool valid(const Data& d){
    if(d.magic!=magic||d.version!=1||d.frames!=frameCount||d.draws!=drawCount||d.poses!=poseCount)return false;
    uint32_t hash=2166136261u;
    const auto* bytes=reinterpret_cast<const unsigned char*>(&d);
    for(std::size_t i=64;i<sizeof(Data);++i)hash=(hash^bytes[i])*16777619u;
    if(hash!=d.checksum||d.offset[0]!=0||d.offset[frameCount]!=drawCount)return false;
    for(unsigned i=0;i<frameCount;++i)
        if(d.offset[i+1]<=d.offset[i]||d.offset[i+1]>drawCount||unsigned(d.offset[i+1]-d.offset[i])>6)return false;
    for(const auto& p:d.pose)if(!p.w||!p.h||p.w>64||p.h>64||unsigned(p.u)+p.w>width||unsigned(p.v)+p.h>height)return false;
    for(const auto& x:d.draw)if(x.pose>=poseCount)return false;
    return true;
}
} // preview
} // cinematic257
