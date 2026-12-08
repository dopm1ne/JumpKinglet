#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>

namespace packed93 {
// Swizzled 64-byte tiles are copied verbatim. A 16 KiB block has at most
// 256 tiles, so an index fits in one byte. References are strictly backward;
// no overlap, cross-block dictionary or dynamic allocation is required.
constexpr std::size_t tileBytes=64,blockBytes=16384;
constexpr uint32_t magic=0x33394b4au; // JK93
inline uint32_t word(const uint8_t* p){
    return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
inline uint32_t checksum(const uint8_t* p,std::size_t n){
    uint32_t h=2166136261u;
    while(n--)h=(h^*p++)*16777619u;
    return h;
}
inline bool decode(const uint8_t* in,std::size_t stored,uint8_t* out,std::size_t expected){
    if(!in||!out||!expected||expected>blockBytes||expected%tileBytes||!stored||stored>expected)return false;
    if(stored==expected){std::memcpy(out,in,expected);return true;}
    const auto tiles=expected/tileBytes, maskBytes=(tiles+7)/8;
    if(stored<maskBytes)return false;
    if(tiles%8&&(in[maskBytes-1]>>(tiles%8)))return false;
    std::size_t at=maskBytes;
    for(std::size_t i=0;i<tiles;++i){
        auto* dst=out+i*tileBytes;
        if(in[i/8]&(1u<<(i%8))){
            if(at>=stored||in[at]>=i)return false;
            std::memcpy(dst,out+std::size_t(in[at++])*tileBytes,tileBytes);
        }else{
            if(stored-at<tileBytes)return false;
            std::memcpy(dst,in+at,tileBytes);at+=tileBytes;
        }
    }
    return at==stored;
}
} // namespace packed93
