#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
namespace perf232 {
constexpr unsigned alpha=32, occlusion=64, residency=128, states=256;
constexpr unsigned modes[]{31,63,95,159,287,511,31};
struct Rect {int x0=0,y0=0,x1=0,y1=0; constexpr bool empty()const{return x0>=x1||y0>=y1;} };
constexpr Rect intersect(Rect a,Rect b){return {std::max(a.x0,b.x0),std::max(a.y0,b.y0),std::min(a.x1,b.x1),std::min(a.y1,b.y1)};}
constexpr bool contains(Rect a,Rect b){return !b.empty()&&a.x0<=b.x0&&a.y0<=b.y0&&a.x1>=b.x1&&a.y1>=b.y1;}
constexpr int area(Rect r){return r.empty()?0:(r.x1-r.x0)*(r.y1-r.y0);}
// Whole texture only: independent of swizzle ordering and atlas sampling.
inline bool transparentSheet(const uint16_t* p,size_t count){if(!p||!count)return false;for(size_t i=0;i<count;++i)if(p[i]&0xf000u)return false;return true;}
// PSP swizzle: 16 bytes x 8 rows. Caller validates source dimensions.
constexpr size_t offset16(unsigned w,unsigned x,unsigned y){return size_t(y/8)*w*8+size_t(x/8)*64+(y%8)*8+x%8;}
inline Rect alphaBounds(const uint16_t* p,unsigned tw,unsigned u,unsigned v,unsigned w,unsigned h){
 Rect b{int(w),int(h),0,0};for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)if(p[offset16(tw,u+x,v+y)]&0xf000u){b.x0=std::min(b.x0,int(x));b.y0=std::min(b.y0,int(y));b.x1=std::max(b.x1,int(x+1));b.y1=std::max(b.y1,int(y+1));}return b;}
// Keep an extra two destination pixels AND one source texel at each boundary.
// Clip, don't change UV endpoints: raster interpolation is unchanged.
inline Rect crop(Rect d,Rect b,int w,int h){if(b.empty()||d.empty()||w<=0||h<=0)return {};int dx=d.x1-d.x0,dy=d.y1-d.y0;
 return intersect(d,{d.x0+std::max(0,b.x0-1)*dx/w-2,d.y0+std::max(0,b.y0-1)*dy/h-2,d.x0+(std::min(w,b.x1+1)*dx+w-1)/w+2,d.y0+(std::min(h,b.y1+1)*dy+h-1)/h+2});}
// Largest contiguous run of fully opaque rows, scanning the logical width only.
inline Rect opaqueRows(const uint16_t* p,unsigned tw,unsigned w,unsigned h){unsigned best=0,start=0,len=0,bstart=0;for(unsigned y=0;y<h;++y){bool solid=true;for(unsigned x=0;x<w;++x)if((p[offset16(tw,x,y)]&0xf000u)!=0xf000u){solid=false;break;}if(solid){if(!len)start=y;++len;if(len>best){best=len;bstart=start;}}else len=0;}return {0,int(bstart),int(w),int(bstart+best)};}
// Trim only an edge that is covered across its full width. Interior holes are not split.
constexpr Rect omitCovered(Rect r,Rect o){if(r.empty()||o.empty())return r;if(contains(o,r))return {};if(o.x0<=r.x0&&o.x1>=r.x1){if(o.y0<=r.y0&&o.y1>r.y0)r.y0=std::min(r.y1,o.y1);else if(o.y1>=r.y1&&o.y0<r.y1)r.y1=std::max(r.y0,o.y0);}return r;}
constexpr size_t aligned64(size_t n){return (n+63)&~size_t(63);}
constexpr bool fits(size_t used,size_t n,size_t cap){return used<=cap&&n<=cap-used;}
constexpr uint32_t victoryFlag=1u<<31;
struct Ending {bool active=false;unsigned age=0;static constexpr unsigned summaryAt=300;void begin(){active=true;age=0;}void tick(unsigned n){if(active)age=std::min(summaryAt,age+std::min(n,summaryAt));}bool summary()const{return active&&age>=summaryAt;}unsigned fade()const{return age<=120?0:std::min(255u,(age-120)*255/120);}unsigned bars()const{return std::min(24u,age*24/60);} };
}
