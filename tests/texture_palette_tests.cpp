#include "texture_palette.hpp"
#include <cassert>
int main(){
 parallax19::Header src{};src.screen=25;src.count=1;src.layer[0].tw=256;src.layer[0].th=64;
 clut231::Header h{};h.magic=0x3133434a;h.screen=25;h.count=5;unsigned off=512;
 for(unsigned i=0;i<5;++i){unsigned w=i<4?512:256,ht=i<4?(i%2?128:256):64;h.e[i]={w,ht,w,4,i<2?0u:2u,off,off+64,w*ht/2};off+=64+w*ht/2;}
 h.bytes=off;assert(clut231::valid(h,off,src));auto bad=h;bad.e[1].indices++;assert(!clut231::valid(bad,off,src));bad=h;bad.e[0].bits=8;assert(!clut231::valid(bad,off,src));bad=h;bad.e[4].indices=0xffffffff;assert(!clut231::valid(bad,off,src));assert(!clut231::valid(h,off-1,src));bad=h;bad.count=13;assert(!clut231::valid(bad,off,src));
 const uint8_t p[]={1,2,3};assert(clut231::checksum(p,3)==0x56cf37abu);
}
