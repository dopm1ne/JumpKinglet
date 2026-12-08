#pragma once
#include <cstdint>
namespace perf233 {
constexpr unsigned candidate=159;
constexpr unsigned modes[]{31,candidate,31};
struct RoomKey {int screen=-1;const void* pixels=nullptr;unsigned mode=0;
 constexpr bool operator==(const RoomKey& b)const{return screen==b.screen&&pixels==b.pixels&&mode==b.mode;}};
constexpr unsigned ticks[]{1,60,132};
constexpr unsigned hops[]{25,24,25,26,25,17,18,17,42,43,42,4,5,4,25};
constexpr unsigned visits=86+sizeof(hops)/sizeof(hops[0]);
constexpr int screen(unsigned i){return i<43?int(i+1):i<86?int(86-i):int(hops[i-86]);}
}
