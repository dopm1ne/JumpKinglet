#include "streaming_budget.hpp"
#include "stream_slot_policy.hpp"
#include "parallax.hpp"
#include "texture_palette.hpp"
#include "test_check.hpp"
#include <set>
int main(){
 static_assert(streaming::nextEligible(2,1,parallax19::eligible)==4);
 static_assert(streaming::nextEligible(13,1,parallax19::eligible)==14);
 static_assert(streaming::nextEligible(43,-1,parallax19::eligible)==42);
 static_assert(streaming::nextEligible(8,1,parallax19::eligible)==-1);
 static_assert(streaming::alignedPayload(1835520,512,parallax19::limit)==1835008);
 static_assert(streaming::alignedPayload(512,512,parallax19::limit)==0);
 static_assert(streaming::demandSlot(3,0,1)==2&&streaming::demandSlot(2,0,1)==0);
 static_assert(streaming::roomVictim({14,15,16},3,1,-1,17)==0);
 // Previous policy chose the forward neighbor 17 while fetching 15.
 static_assert(streaming::roomVictim({14,16,17},3,1,-1,15)==2);
 static_assert(streaming::roomVictim({14,16,17},3,1,-1,15,17)==0);
 static_assert(streaming::roomVictim({14,16,17},3,1,0,15,17)==-1);
 static_assert(streaming::demandVictim({17,16,-1},3,1,-1,15)==2);
 static_assert(streaming::demandVictim({15,16,22},3,1,-1,17)==2);
 static_assert(streaming::demandVictim({15,16,22},3,1,2,17)==0);
 static_assert(streaming::demandVictim({15,16,-1},2,1,0,17)==1);

 static_assert(clut231::slotBytes(511)==0&&clut231::slotBytes(512)==512&&clut231::slotBytes(513)==576);
 static_assert(clut231::slotBytes(clut231::limit)==clut231::limit&&clut231::slotBytes(clut231::limit+1)==0);
 static_assert(clut231::slotFits(1024*1024,5*1024*1024,1024*1024));
 static_assert(!clut231::slotFits(1024*1024,5*1024*1024-1,1024*1024));
 static_assert(!clut231::slotFits(1024*1024,6*1024*1024,1024*1024-1));
 static_assert(!clut231::slotFits(0,6*1024*1024,6*1024*1024));
int a=0,b=0;using namespace perf233;JK_CHECK(!(RoomKey{25,&a,159}==RoomKey{24,&a,159}));JK_CHECK(!(RoomKey{25,&a,159}==RoomKey{25,&b,159}));JK_CHECK(!(RoomKey{25,&a,159}==RoomKey{25,&a,31}));JK_CHECK((RoomKey{25,&a,159}==RoomKey{25,&a,159}));std::set<int> f,r;for(unsigned i=0;i<43;++i){f.insert(screen(i));r.insert(screen(43+i));}JK_CHECK(f==r&&f.size()==43&&*f.begin()==1&&*f.rbegin()==43);JK_CHECK(screen(86)==25&&screen(visits-1)==25);static_assert(candidate==159 && !(candidate&32) && !(candidate&64) && !(candidate&256));}
