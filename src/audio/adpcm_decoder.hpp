#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>
namespace adpcm12 {
constexpr int frames=2048, blockBytes=2056, headerBytes=16;
inline constexpr int steps[]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
inline constexpr int indexes[]={-1,-1,-1,-1,2,4,6,8};
inline uint32_t le32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
inline uint32_t frameCount(const uint8_t* header, uint64_t bytes){
    if(!header||bytes<headerBytes||std::memcmp(header,"JKAD",4)!=0||
       le32(header+4)!=1||le32(header+8)!=44100)return 0;
    const auto count=le32(header+12);
    return count&&bytes==headerBytes+(uint64_t(count)+frames-1)/frames*blockBytes?count:0;
}
constexpr uint32_t pcmFrameCount(uint64_t bytes){
    return bytes>=4&&bytes%4==0&&bytes/4<=std::numeric_limits<uint32_t>::max()
        ?static_cast<uint32_t>(bytes/4):0;
}
// Validate both channels before touching the output buffer.
inline bool decode(const uint8_t* block,int16_t* pcm){
    if(!block||!pcm)return false;
    for(int c=0;c<2;++c)if(block[4*c+2]>88||block[4*c+3])return false;
    for(int c=0;c<2;++c){const uint8_t* h=block+4*c;const unsigned raw=unsigned(h[0])|(unsigned(h[1])<<8);
        int pred=raw>=32768u?int(raw)-65536:int(raw),index=h[2];const uint8_t* in=block+8+c*1024;
        for(int i=0;i<frames;++i){int v=(i&1)?in[i/2]&15:in[i/2]>>4;int s=steps[index],d=s>>3;if(v&4)d+=s;if(v&2)d+=s>>1;if(v&1)d+=s>>2;pred=std::clamp(pred+((v&8)?-d:d),-32768,32767);index=std::clamp(index+indexes[v&7],0,88);pcm[i*2+c]=int16_t(pred);}}
    return true;
}
}
