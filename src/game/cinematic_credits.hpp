#pragma once
namespace credits261 {
// Nine original credit groups; labels are local English renderings of the
// observed localization keys. Card boundaries are an estimate constrained
// by the final observed camera key and OnEnd, not measured text draws.
constexpr unsigned first=2035,cardTicks=334,count=9,fadeTicks=60;
constexpr unsigned finalFade=first+cardTicks*count,finalPause=120,end=finalFade+180+finalPause;
struct Sample {unsigned index,alpha;bool visible;};
constexpr Sample sample(unsigned tick){
    if(tick<first||tick>=finalFade)return {0,0,false};
    const unsigned local=tick-first,phase=local%cardTicks;
    const unsigned a=phase<fadeTicks?phase*255/fadeTicks:phase>=cardTicks-fadeTicks?(cardTicks-phase)*255/fadeTicks:255;
    return {local/cardTicks,a,a!=0};
}
constexpr unsigned black(unsigned tick){
    if(tick<=finalFade)return 0;
    if(tick>=finalFade+180)return 255;
    return (tick-finalFade)*255/180;
}
static_assert(finalFade==5041&&end==5341);
static_assert(!sample(first-1).visible&&!sample(first).visible);
static_assert(sample(first+60).alpha==255&&sample(first+333).index==0);
static_assert(sample(first+334+60).index==1);
static_assert(sample(finalFade-1).index==8&&!sample(finalFade).visible);
static_assert(black(finalFade)==0&&black(finalFade+90)==127&&black(finalFade+180)==255);
}
