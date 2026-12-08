#pragma once
#include "profile_store.hpp"
#include "dialogue.hpp"
#include "runtime_budget.hpp"
#include "cinematic_actor_preview.hpp"
namespace content240 {
struct Ending {
 bool active=false; unsigned age=0; bool observed=false;
 static constexpr unsigned flightStart=600,flightEnd=969,summaryAt=flightEnd+180;
 // Opt-in measured draw sequence, followed by the provisional native summary.
 // This does not claim original credit/fade timing.
 static constexpr unsigned observedFrames=cinematic257::preview::frameCount;
 constexpr unsigned endFlight()const{return observed?observedFrames:flightEnd;}
 constexpr unsigned summaryTick()const{return endFlight()+180;}
 constexpr unsigned referenceTick()const{return cinematic257::preview::firstTick+std::min(age,observedFrames-1);}
 void begin(bool replay=false){active=true;age=0;observed=replay;}
 void tick(unsigned n){if(active)age=std::min(summaryTick(),age+std::min(n,summaryTick()));}
 bool summary()const{return active&&age>=summaryTick();}
 unsigned fade()const{return age<=endFlight()?0:std::min(255u,(age-endFlight())*255/120);}
 unsigned bars()const{return observed?0u:std::min(24u,age*24/60);}
};
inline void complete(session09::Stats& s){s.awards|=perf232::victoryFlag|dialogue20::completed;s.best=100;}
inline bool verifiedVictory(const session10::Store& store,const session09::Stats& stats){if(store.slot<0)return false;char p[96];store.path(p,sizeof(p),store.slot);session10::Store::Rec r{};return safe14::readRecord(p,r)==safe14::Valid&&r[0]==0x30314b4a&&r[1]==store.key&&r[2]==store.seq&&r.back()==store.checksum(r)&&r[10]==stats.ticks&&r[11]==stats.jumps&&r[12]==stats.falls&&r[13]==100&&r[14]==stats.awards&&r[15]==stats.inventory&&(r[14]&(perf232::victoryFlag|dialogue20::completed))==(perf232::victoryFlag|dialogue20::completed);}
}
