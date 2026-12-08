#pragma once
#include <array>
#include <cstdint>

namespace devcenter {
enum class Check : unsigned { System, Resources, Physics, FramePacing, Audio, Storage, Count };
enum class Status : unsigned { NotRun, Sampled, Fail, Blocked, Cancelled };
constexpr unsigned count=static_cast<unsigned>(Check::Count);
constexpr const char* names[count]={"SYSTEM / MEMORY / POWER","CAMPAIGN RESOURCES","PHYSICS SMOKE","GPU / FRAME PACING","AUDIO COUNTERS","STORAGE PROBE"};
constexpr const char* statusName(Status s){
    switch(s){case Status::Sampled:return "sampled";case Status::Fail:return "fail";case Status::Blocked:return "blocked";case Status::Cancelled:return "cancelled";default:return "not_run";}
}
struct Result {Status status=Status::NotRun;uint32_t a=0,b=0,c=0,d=0;uint64_t elapsedUs=0;};
using Results=std::array<Result,count>;
// Only rising edges from the credits page count. A held button cannot unlock.
// Unsigned subtraction handles VBlank counter wrap.
struct Unlock {
    unsigned presses=0;uint32_t start=0;
    bool update(bool credits,bool triangleEdge,bool otherEdge,uint32_t now){
        if(!credits||otherEdge){presses=0;return false;}
        if(presses&&now-start>120)presses=0;
        if(!triangleEdge)return false;
        if(!presses)start=now;
        if(++presses<3)return false;
        presses=0;return true;
    }
};
struct AudioSnapshot {uint32_t blocks,errors,late,empty;int request,actual;};
inline Result audioWindow(AudioSnapshot before,AudioSnapshot after,uint64_t us){
    const uint32_t blocks=after.blocks-before.blocks,errors=after.errors-before.errors,
        late=after.late-before.late,empty=after.empty-before.empty;
    const auto status=errors||late||empty?Status::Fail:
        blocks&&before.request==after.request&&after.request==after.actual&&after.request>0?Status::Sampled:Status::Blocked;
    return {status,blocks,errors,late,empty,us};
}
// PSP power APIs return negative error codes when a sensor is unavailable.
constexpr bool batteryPercentValid(int v){return v>=0&&v<=100;}
constexpr bool batteryTempValid(int v){return v>=0&&v<=100;}
constexpr bool batteryVoltageValid(int v){return v>0&&v<=6000;}
constexpr bool externalPowerValid(int v){return v==0||v==1;}
struct FrameStats {
    uint32_t frames=0,missed=0,maxUs=0;
    uint64_t elapsed=0;
    void add(uint32_t us,uint32_t vblanks){
        ++frames;elapsed+=us;if(us>maxUs)maxUs=us;
        if(vblanks>1)missed+=vblanks-1;
    }
};
}
