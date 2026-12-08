#pragma once
#include <cstdint>
#include <cstddef>
namespace cinematic257 {
namespace sky {
constexpr unsigned pageWords=512*384,magic=0x37324b53;
struct alignas(64) Data {
    uint32_t magic,version,checksum;
    uint8_t reserved[52];
    uint16_t background[pageWords],midground[pageWords];
};
static_assert(offsetof(Data,background)==64&&sizeof(Data)==786496);
inline bool valid(const Data& d){
    if(d.magic!=magic||d.version!=1)return false;
    uint32_t h=2166136261u;const auto* b=reinterpret_cast<const uint8_t*>(&d);
    for(std::size_t i=64;i<sizeof(Data);++i)h=(h^b[i])*16777619u;
    return h==d.checksum;
}
}
}
