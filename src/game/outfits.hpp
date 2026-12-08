#pragma once
#include "run_statistics.hpp"
#include "dialogue.hpp"
#include "runtime_budget.hpp"
namespace outfit251 {
enum Item : unsigned {Cap=0, Ring=1, Shoes=2, Crown=3, Back=4};
constexpr unsigned toggles=(1u<<Cap)|(1u<<Shoes)|(1u<<Crown);
inline bool owned(const session09::Stats& s,unsigned i){switch(i){case Cap:return (s.inventory&1)!=0;case Ring:return (s.awards&dialogue20::goldRing)!=0;case Shoes:return (s.awards&dialogue20::shoes)!=0;case Crown:return (s.awards&perf232::victoryFlag)!=0;default:return false;}}
inline bool enabled(const session09::Stats& s,unsigned disabled,unsigned i){return i<Back&&owned(s,i)&&!(disabled&(1u<<i));}
// Bits describe cap and shoes, not the inventory enum.
inline unsigned observedWearMask(const session09::Stats& s,unsigned disabled){
    return unsigned(enabled(s,disabled,Cap))|(unsigned(enabled(s,disabled,Shoes))<<1);
}
inline bool observedEndingCompatible(const session09::Stats& s,unsigned disabled,unsigned available=0){
    return (observedWearMask(s,disabled)&~available)==0;
}
inline bool toggle(const session09::Stats& s,unsigned& disabled,unsigned i){if(i>=Back||!(toggles&(1u<<i))||!owned(s,i))return false;disabled^=1u<<i;return true;}
// Original ItemEquipOptions returns true for unspecified items. Ownership remains separate.
constexpr unsigned packOptions(unsigned old,unsigned disabled){return old+72u*(disabled&toggles);}
constexpr unsigned oldOptions(unsigned packed){return packed%72;}
constexpr unsigned disabledOptions(unsigned packed){return packed/72;}
constexpr bool validOptions(unsigned packed){return !(disabledOptions(packed)&~toggles);}
}
