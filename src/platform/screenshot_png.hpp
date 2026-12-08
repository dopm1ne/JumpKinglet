#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace screenshot {
// Physical PSP button mask, evaluated before remapping. Once triggered,
// keep the chord consumed until all three keys have been released.
struct Chord {
    bool latched=false;
    bool update(unsigned buttons,unsigned mask,unsigned allowed) {
        if(latched){if(!(buttons&mask))latched=false;return false;}
        if((buttons&allowed)!=mask)return false;
        latched=true;return true;
    }
    unsigned filter(unsigned buttons,unsigned mask) const {
        return latched?buttons&~mask:buttons;
    }
};
inline void be32(uint8_t* p,uint32_t v) {
    p[0]=uint8_t(v>>24);p[1]=uint8_t(v>>16);p[2]=uint8_t(v>>8);p[3]=uint8_t(v);
}
constexpr std::array<uint32_t,256> makeCrcTable(){
    std::array<uint32_t,256> table{};
    for(unsigned i=0;i<256;++i){uint32_t c=i;for(unsigned j=0;j<8;++j)c=(c>>1)^((c&1)?0xedb88320u:0u);table[i]=c;}
    return table;
}
inline constexpr auto crcTable=makeCrcTable();
inline uint32_t crc(uint32_t c,const uint8_t* p,size_t n) {
    for(size_t i=0;i<n;++i)c=(c>>8)^crcTable[(c^p[i])&255u];
    return c;
}
inline uint8_t expand5(unsigned v){return uint8_t((v<<3)|(v>>2));}
inline uint8_t expand6(unsigned v){return uint8_t((v<<2)|(v>>4));}
// PSP GU_PSM_5650 is BGR565 (red in bits 0..4). Write RGB PNG.
// No compression library, allocation, or full-size RGB staging image.
// Single zlib stream, one stored deflate block per scanline, one IDAT.
template<class Sink> bool png(Sink&& out,const volatile uint16_t* px,
                                unsigned w,unsigned h,unsigned stride) {
    if(!px||!w||!h||w>480||h>272||stride<w)return false;
    const uint8_t signature[]{137,80,78,71,13,10,26,10};
    if(!out(signature,8))return false;
    auto chunk=[&](const char* type,const uint8_t* data,uint32_t n){
        uint8_t head[8],tail[4];be32(head,n);
        for(unsigned i=0;i<4;++i)head[4+i]=uint8_t(type[i]);
        uint32_t c=crc(0xffffffffu,head+4,4);c=crc(c,data,n);be32(tail,c^0xffffffffu);
        return out(head,8)&&(!n||out(data,n))&&out(tail,4);
    };
    uint8_t ihdr[13]{};be32(ihdr,w);be32(ihdr+4,h);ihdr[8]=8;ihdr[9]=2;
    if(!chunk("IHDR",ihdr,13))return false;
    const unsigned rowSize=1+3*w,blockSize=5+rowSize;
    uint8_t idat[8];be32(idat,2+h*blockSize+4);
    idat[4]='I';idat[5]='D';idat[6]='A';idat[7]='T';
    if(!out(idat,8))return false;
    uint32_t c=crc(0xffffffffu,idat+4,4),a=1,b=0;
    const uint8_t zhead[]{0x78,0x01};
    auto emit=[&](const uint8_t* p,size_t n){c=crc(c,p,n);return out(p,n);};
    if(!emit(zhead,2))return false;
    std::array<uint8_t,5+1+480*3> block{};
    for(unsigned y=0;y<h;++y){
        block[0]=uint8_t(y+1==h);block[1]=uint8_t(rowSize);block[2]=uint8_t(rowSize>>8);
        const unsigned inv=(~rowSize)&0xffffu;block[3]=uint8_t(inv);block[4]=uint8_t(inv>>8);
        block[5]=0;
        for(unsigned x=0;x<w;++x){
            const uint16_t v=px[y*stride+x];const unsigned i=6+3*x;
            block[i]=expand5(v&31u);block[i+1]=expand6((v>>5)&63u);block[i+2]=expand5(v>>11);
        }
        for(unsigned i=5;i<blockSize;++i){a+=block[i];if(a>=65521u)a-=65521u;b+=a;if(b>=65521u)b-=65521u;}
        if(!emit(block.data(),blockSize))return false;
    }
    uint8_t tail[4];be32(tail,(b<<16)|a);if(!emit(tail,4))return false;
    be32(tail,c^0xffffffffu);
    return out(tail,4)&&chunk("IEND",nullptr,0);
}
} // namespace screenshot
