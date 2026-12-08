#include "reference_rules.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
using namespace platformer;
int main(){
 using namespace fidelity022;
 CHECK(iceInput(0,1)==51);CHECK(iceInput(896,1)==896);CHECK(iceInput(-896,1)==-845);
 CHECK(towards(25,0,26)==0);CHECK(towards(-25,0,26)==0);
 auto l=projectFloor(0,8*unit,-1);auto r=projectFloor(0,8*unit,1);
 CHECK(l.inward&&l.x==-4*unit&&l.y==4*unit);CHECK(r.inward&&r.x==4*unit&&r.y==4*unit);
 CHECK(!projectFloor(6*unit,unit,1).inward);CHECK(!projectFloor(0,unit,0).inward);
 CHECK(endingEligible(42,336,true));CHECK(!endingEligible(41,336,true));CHECK(!endingEligible(42,335,true));CHECK(!endingEligible(42,336,false));
 static Terrain12 t;static uint64_t rows[45]{};constexpr uint64_t full=(uint64_t(1)<<60)-1;
 rows[43]=rows[44]=full;t.rows[Terrain12::Solid][43]=t.rows[Terrain12::Solid][44]=full;t.rows[Terrain12::Ice][43]=full;
 World w{rows,1,{358,66,2560,2560,12,36,896,0,1,62,128}};w.controlProfile11=true;w.terrain12=&t;
 Player p{};p.x=200*unit;p.y=344*unit-bodyHeight;p.grounded=true;p.vx=896;
 int x=p.x;step(p,{},w);CHECK(p.x-x==896&&p.vx==870&&p.grounded);
 p.vx=-896;x=p.x;step(p,{},w);CHECK(p.x-x==-896&&p.vx==-870);
 p.vx=0;x=p.x;step(p,{false,true,false},w);CHECK(p.x-x==51&&p.vx==25);
 p.vx=896;x=p.x;step(p,{false,true,false},w);CHECK(p.x-x==896&&p.vx==870);
 puts("Ice input, post-move braking, momentum, slope projection and ending predicate passed.");
}
