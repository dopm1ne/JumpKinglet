#pragma once
#include <array>
#include <cstddef>

namespace streaming {
constexpr bool optionalSlotFits(std::size_t freeBytes,std::size_t largest,std::size_t slotBytes){
    constexpr std::size_t reserve=4*1024*1024, alignment=64;
    return freeBytes>=reserve&&freeBytes-reserve>=slotBytes&&
        largest>=alignment&&largest-alignment>=slotBytes;
}
// Call only after previous GE work has finished. A prediction owns its slot
// until completion; the current slot can be reused for a synchronous demand.
constexpr int demandSlot(int capacity, int current, int pending) {
    if (capacity < 1 || capacity > 3) return -1;
    for (int i = 0; i < capacity; ++i)
        if (i != current && i != pending) return i;
    return current >= 0 && current < capacity && current != pending ? current : -1;
}

constexpr bool matchingPrediction(int pending, int target, int demand) {
    return pending >= 0 && target == demand;
}

 // Room IDs are bounded by the validated campaign. Prefer an empty slot, then
// the farthest non-current, non-pending room; never evict a GE/worker owner.
constexpr int roomVictim(const std::array<int, 3>& rooms, int capacity,
                         int current, int pending, int requested,int protectedRoom=-1) {
    if (capacity < 1 || capacity > 3 || requested < 0 || requested >= 64) return -1;
    int best = -1;
    for (int i = 0; i < capacity; ++i) {
        if (i == current || i == pending || (protectedRoom>=0&&rooms[i]==protectedRoom)) continue;
        if (rooms[i] < 0) return i;
        const auto distance = [requested](int room) {
            return room > requested ? room - requested : requested - room;
        };
        if (best < 0 || distance(rooms[i]) > distance(rooms[best])) best = i;
    }
    return best;
}
// Prefer empty / distant slots for demand rather than the first index.
// The previous active slot can be reused only after GE synchronization.
constexpr int demandVictim(const std::array<int,3>& rooms,int capacity,int current,int pending,int requested){
    const int spare=roomVictim(rooms,capacity,current,pending,requested);
    return spare>=0?spare:demandSlot(capacity,current,pending);
}
// Sidecar search spans a short gap, not an entire distant region.
template<class Eligible> constexpr int nextEligible(int screen,int direction,Eligible eligible){
    if(direction!=1&&direction!=-1)return -1;
    for(int distance=1;distance<=3;++distance){
        const int next=screen+distance*direction;
        if(next<1||next>43)break;
        if(eligible(next))return next;
    }
    return -1;
}
constexpr std::size_t alignedPayload(std::size_t fileBytes,std::size_t header,std::size_t limit){
    if(fileBytes<=header||fileBytes-header>limit)return 0;
    const auto bytes=fileBytes-header;
    return (bytes+63u)&~std::size_t(63u);
}
} // namespace streaming
