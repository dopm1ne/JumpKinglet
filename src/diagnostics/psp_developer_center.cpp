#include "psp_developer_center.hpp"
#include "gu_renderer.hpp"
#include "psp_effects.hpp"
#include "hardware_capture.hpp"
#include <pspctrl.h>
#include <psppower.h>
#include <pspuser.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstring>

#ifndef JK_SOURCE_COMMIT
#define JK_SOURCE_COMMIT "unknown"
#endif

namespace devcenter {
namespace {
using Hardware=Hardware16;
struct System {
    int cpu,bus,freeBytes,largest,battery,temp,voltage,ac;
    unsigned firmware;
};
System system(){
    return {scePowerGetCpuClockFrequencyInt(),scePowerGetBusClockFrequencyInt(),
        int(sceKernelTotalFreeMemSize()),int(sceKernelMaxFreeMemSize()),
        scePowerGetBatteryLifePercent(),scePowerGetBatteryTemp(),scePowerGetBatteryVolt(),
        scePowerIsPowerOnline(),unsigned(sceKernelDevkitVersion())};
}
bool stop(const Context& ctx){
    sceKernelCheckCallback();
    return ctx.interrupted&&ctx.interrupted();
}
bool powerSafe(){
    const int battery=scePowerGetBatteryLifePercent(),temp=scePowerGetBatteryTemp();
    return (battery<0||battery>15)&&(temp<0||temp<45);
}
bool reportsDir(){
    if(mkdir("reports",0777)==0)return true;
    if(errno!=EEXIST)return false;
    struct stat st{};return stat("reports",&st)==0&&S_ISDIR(st.st_mode);
}
bool newDirectory(char (&path)[96]){
    if(!reportsDir())return false;
    const unsigned stamp=unsigned(sceKernelGetSystemTimeWide());
    for(unsigned i=0;i<1000;++i){
        std::snprintf(path,sizeof(path),"reports/run-%08x-%03u",stamp,i);
        if(mkdir(path,0777)==0)return true;
        if(errno!=EEXIST)return false;
    }
    return false;
}
Result storage(){
    char dir[96],path[128];
    if(!newDirectory(dir))return {Status::Fail,0,0,0};
    std::snprintf(path,sizeof(path),"%s/storage-probe.tmp",dir);
    const char expected[]="JumpKinglet isolated diagnostic";
    int fd=::open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
    bool ok=fd>=0;
    if(ok){ok=Hardware::writeFormat(fd,"%s",expected);const bool closed=close(fd)==0;ok=closed&&ok;}
    char actual[sizeof(expected)]{};
    if(ok){
        fd=::open(path,O_RDONLY);
        if(fd<0)ok=false;
        else{
            const auto n=read(fd,actual,sizeof(actual));
            const bool closed=close(fd)==0;
            ok=closed&&n==sizeof(expected)-1&&std::memcmp(actual,expected,sizeof(expected)-1)==0;
        }
    }
    const bool removed=unlink(path)==0;
    const bool directoryRemoved=rmdir(dir)==0;
    return {ok&&removed&&directoryRemoved?Status::Sampled:Status::Fail,unsigned(ok),unsigned(removed),unsigned(directoryRemoved)};
}
Result physics(){
    // Local deterministic demo simulation, not original PC trajectory parity.
    const auto& w=platformer::demoWorld();
    platformer::Player p{};
    if(!platformer::validBody(w,p))return {Status::Blocked,0,0,0};
    unsigned valid=0,landed=0;
    for(unsigned i=0;i<180;++i){
        platformer::step(p,{false,false,i<18},w);
        if(platformer::validBody(w,p))++valid;
        if(p.grounded)++landed;
    }
    return {valid==180&&landed?Status::Sampled:Status::Fail,180,valid,landed};
}
void begin(const Context& ctx){
    sceGuStart(GU_DIRECT,ctx.guList);
    sceGuScissor(0,0,480,272);
    sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_ALPHA_TEST);sceGuDisable(GU_BLEND);
    sceGuClearColor(0xff141414);sceGuClear(GU_COLOR_BUFFER_BIT);
}
void present(){
    sceGuFinish();sceGuSync(GU_SYNC_FINISH,GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();sceGuSwapBuffers();
}
void text(const char* s,int y,unsigned color=0xffeeeeee,int x=240,int scale=1){
    psp_effects::label(s,y,scale,color,x);
}
Result pacing(const Context& ctx){
    FrameStats f{};
    sceDisplayWaitVblankStart();
    auto last=sceKernelGetSystemTimeWide();
    auto vb=sceDisplayGetVcount();
    for(unsigned i=0;i<120;++i){
        if(stop(ctx)||(i%30==0&&!powerSafe()))return {Status::Cancelled,f.frames,f.missed,f.maxUs,0,f.elapsed};
        SceCtrlData pad{};sceCtrlPeekBufferPositive(&pad,1);
        if(pad.Buttons&PSP_CTRL_CIRCLE)return {Status::Cancelled,f.frames,f.missed,f.maxUs,0,f.elapsed};
        begin(ctx);
        for(int r=0;r<32;++r)gu::rectangle((r*13+int(i))%440,24+r*6,30,4,0xff89a36c);
        text("SYNTHETIC GPU / FRAME TEST",232);present();
        const auto now=sceKernelGetSystemTimeWide();const auto v=sceDisplayGetVcount();
        f.add(uint32_t(now-last),uint32_t(v-vb));last=now;vb=v;
    }
    return {f.missed?Status::Fail:Status::Sampled,f.frames,f.missed,f.maxUs,0,f.elapsed};
}
Result audio(const Context& ctx){
    if(!ctx.readAudio||!powerSafe())return {Status::Blocked};
    begin(ctx);text("OBSERVING CURRENT AUDIO STREAM",116);
    text("CIRCLE CANCELS",142);present();
    const auto before=ctx.readAudio(ctx.audioOwner);
    const auto start=sceKernelGetSystemTimeWide();
    for(unsigned i=0;i<120;++i){
        if(stop(ctx)||(i%30==0&&!powerSafe()))return {Status::Cancelled};
        SceCtrlData pad{};sceCtrlPeekBufferPositive(&pad,1);
        if(pad.Buttons&PSP_CTRL_CIRCLE)return {Status::Cancelled};
        sceDisplayWaitVblankStart();
    }
    return audioWindow(before,ctx.readAudio(ctx.audioOwner),sceKernelGetSystemTimeWide()-start);
}
Result run(const Context& ctx,Check c){
    if(stop(ctx))return {Status::Cancelled,0,0,0};
    switch(c){
    case Check::System:{const auto s=system();return {s.freeBytes>0&&s.cpu>0?Status::Sampled:Status::Blocked,unsigned(s.cpu>0?s.cpu:0),unsigned(s.freeBytes>0?s.freeBytes:0),unsigned(s.largest>0?s.largest:0)};}
    case Check::Resources:return {ctx.world.rows&&ctx.world.roomCount>0&&ctx.world.roomCount<=64&&platformer::validPhysics(ctx.world.physics)?Status::Sampled:Status::Fail,unsigned(ctx.world.roomCount),ctx.resourceMask,0};
    case Check::Physics:return physics();
    case Check::FramePacing:return pacing(ctx);
    case Check::Audio:return audio(ctx);
    case Check::Storage:return powerSafe()?storage():Result{Status::Blocked,0,0,0};
    default:return {};
    }
}
bool writeReport(const Context& ctx,const Results& results,const char* path){
    const int fd=::open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
    if(fd<0)return false;
    const auto s=system();
    bool ok=Hardware::writeFormat(fd,"section,key,status,a,b,c,d,elapsed_us\nsystem,version,%s,0,0,0,0,0\nsystem,commit,%s,0,0,0,0,0\nsystem,platform,unverified,0,0,0,0,0\nsystem,model,unknown,0,0,0,0,0\nsystem,firmware_raw,observed,%u,0,0,0,0\nsystem,clock_mhz,observed,%d,%d,0,0,0\nsystem,memory_bytes,observed,%d,%d,0,0,0\nsystem,campaign,observed,%u,0,0,0,0\n",JUMPKINGLET_VERSION,JK_SOURCE_COMMIT,s.firmware,s.cpu,s.bus,s.freeBytes,s.largest,ctx.campaign);
    auto sensor=[&](const char* key,int value,bool valid){
        // Leave measurement empty if unavailable; retain the raw API value
        // in b for diagnosing emulator/firmware compatibility.
        if(valid)ok=Hardware::writeFormat(fd,"system,%s,observed,%d,%d,0,0,0\n",key,value,value)&&ok;
        else ok=Hardware::writeFormat(fd,"system,%s,unavailable,,%d,0,0,0\n",key,value)&&ok;
    };
    sensor("battery_percent",s.battery,batteryPercentValid(s.battery));
    sensor("battery_temp_c",s.temp,batteryTempValid(s.temp));
    sensor("battery_voltage_mv",s.voltage,batteryVoltageValid(s.voltage));
    sensor("external_power",s.ac,externalPowerValid(s.ac));
    constexpr const char* keys[count]={"system","resources","physics","frame_pacing","audio","storage"};
    for(unsigned i=0;i<count;++i){const auto& r=results[i];ok=Hardware::writeFormat(fd,"check,%s,%s,%u,%u,%u,%u,%llu\n",keys[i],statusName(r.status),static_cast<unsigned>(r.a),static_cast<unsigned>(r.b),static_cast<unsigned>(r.c),static_cast<unsigned>(r.d),static_cast<unsigned long long>(r.elapsedUs))&&ok;}
    const bool closed=close(fd)==0;ok=closed&&ok;
    if(!ok)unlink(path);
    return ok;
}
bool exportResults(const Context& ctx,const Results& results){
    char dir[96],path[128];
    if(!newDirectory(dir))return false;
    std::snprintf(path,sizeof(path),"%s/report.csv",dir);
    return writeReport(ctx,results,path);
}
}
bool smokeReport(const Context& ctx,const char* path){
    Results r{};
    for(unsigned i=0;i<count;++i){
        if(i==unsigned(Check::FramePacing)||i==unsigned(Check::Audio))continue; // never perturb integrated timing
        r[i]=run(ctx,static_cast<Check>(i));
    }
    return writeReport(ctx,r,path);
}
void open(const Context& ctx){
    Results results{};
    unsigned selected=0,prior=PSP_CTRL_TRIANGLE;
    constexpr unsigned items=count+3;
    const char* message="SELECT A CHECK";
    while(!stop(ctx)){
        SceCtrlData pad{};sceCtrlPeekBufferPositive(&pad,1);
        const unsigned pressed=pad.Buttons&~prior;prior=pad.Buttons;
        if(pressed&PSP_CTRL_CIRCLE)break;
        if(pressed&PSP_CTRL_UP)selected=(selected+items-1)%items;
        if(pressed&PSP_CTRL_DOWN)selected=(selected+1)%items;
        if((pressed&PSP_CTRL_TRIANGLE)||((pressed&(PSP_CTRL_CROSS|PSP_CTRL_SQUARE))&&selected==count+1)){
            message=exportResults(ctx,results)?"REPORT SAVED IN REPORTS":"EXPORT FAILED";
        }else if(pressed&(PSP_CTRL_CROSS|PSP_CTRL_SQUARE)){
            if(selected==count+2)break;
            if(selected==count){
                for(unsigned i=0;i<count&&!stop(ctx);++i){
                    results[i]=run(ctx,static_cast<Check>(i));
                    if(results[i].status==Status::Cancelled)break;
                }
                message="QUICK CHECKS FINISHED";
            }else{results[selected]=run(ctx,static_cast<Check>(selected));message="CHECK FINISHED";}
            // Consume the held input after a synchronous test.
            sceCtrlPeekBufferPositive(&pad,1);prior=pad.Buttons;
        }
        begin(ctx);
        text("JUMPKINGLET DEVELOPER CENTER",12,0xff83c6a4,240,2);
        text("READ ONLY GAME STATE - LOCAL REPORTS",34);
        for(unsigned i=0;i<items;++i){
            const int y=50+19*int(i);
            if(i==selected)gu::rectangle(12,y-3,456,15,0xff394b3a);
            const char* name=i<count?names[i]:i==count?"QUICK DIAGNOSTICS":i==count+1?"EXPORT REPORT":"BACK";
            text(name,y,0xffeeeeee,146);
            if(i<count){
                const auto st=results[i].status;
                const char* label=st==Status::Sampled?"SAMPLED":st==Status::Fail?"FAIL":st==Status::Blocked?"BLOCKED":st==Status::Cancelled?"CANCELLED":"NOT RUN";
                text(label,y,st==Status::Fail?0xff7777ff:0xffa7cfa7,391);
            }
        }
        text(message,229);text("X SELECT / O BACK / TRIANGLE EXPORT",250,0xffa0a0a0);
        present();
    }
}
}
