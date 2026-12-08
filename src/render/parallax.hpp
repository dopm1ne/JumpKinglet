#pragma once
#include <cstdint>
#include <cstddef>
#include <algorithm>
namespace parallax19 {
constexpr uint32_t magic=0x39314b4a; // JK19
constexpr unsigned pageBytes=512*384*2, baseBytes=2*pageBytes, limit=2*1024*1024;
constexpr unsigned maxScrollSprites=64; // Bound GU list growth for repeating strips.
struct Layer {uint32_t offset,tw,th,w,h,cx,cy,fps; int32_t position,speedMilli; uint32_t front,reserved;};
struct Header {uint32_t tag,screen,count,bytes; Layer layer[8]; uint32_t pad[28];};
static_assert(sizeof(Layer)==48 && sizeof(Header)==512);
constexpr bool eligible(int screen){return (screen>=4&&screen<=6)||(screen>=14&&screen<=25)||(screen>=40&&screen<=42);}
inline bool power2(uint32_t n){return n>=8&&n<=512&&!(n&(n-1));}
inline bool valid(const Header& h,int screen){
 if(h.tag!=magic||h.screen!=unsigned(screen)||!eligible(screen)||!h.count||h.count>8||h.bytes<baseBytes||h.bytes>limit)return false;
 unsigned sprites=0;
 for(unsigned i=0;i<h.count;++i){const auto& l=h.layer[i];
  if(!power2(l.tw)||!power2(l.th)||!l.w||!l.h||!l.cx||!l.cy||l.cx>8||l.cy>8||l.w>l.tw/l.cx||l.h>l.th/l.cy||l.fps>60||l.front>1||l.reserved||l.position<-512||l.position>512||l.speedMilli<-100000||l.speedMilli>100000||l.offset<baseBytes||l.offset%64||uint64_t(l.offset)+uint64_t(l.tw)*l.th*2>h.bytes)return false;
  sprites+=l.fps?2:479/l.w+2;
 }
 return sprites<=maxScrollSprites;
}
// XML speed is interpreted as logical pixels per second; exact original phase/wrap remains to be compared.
inline unsigned frame(const Layer& l,uint32_t tick,bool enabled){return enabled?unsigned((uint64_t(tick)*l.fps/60)%(l.cx*l.cy)):0;}
inline int period(const Layer& l){return l.fps?480+int(l.w):int(l.w);}
inline int phase(const Layer& l,uint32_t tick,bool enabled){if(!enabled)return 0;const int p=period(l);int64_t x=(int64_t(tick)*l.speedMilli/60000)%p;return int((x+p)%p);}
}
