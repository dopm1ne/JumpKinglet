#include "psp_audio_audit.hpp"
#if JK_DEV_TOOLS
#include "music_stream.hpp"
#include "diagnostic_report_io.hpp"
#include <pspuser.h>
#include <unistd.h>

namespace diagnostic {
// Confirm each requested stream actually delivered output; state transitions and
// cumulative counters are observed, not an acoustic or waveform comparison.
void runAudioAudit(int campaign,const std::array<unsigned char,64>& zones,CampaignMusic& music,ReportIo& reportIo,bool(*cancel253)()){
    FILE* f=reportIo.open("jk-diag266-audio.csv","w");if(!f)return;
    reportIo.print(f,"zone,expected_id,actual_id,blocks,errors,elapsed_ms,status\n");
    bool seen[128]{};
    auto trial=[&](int z){
        const int expected=z==-2?2:z<0?1:(campaign+2)*128+z;
        const auto start=sceKernelGetSystemTimeWide();const auto before=music.audit260();
        if(z==-2)music.opening();else if(z<0)music.menu();else music.start(campaign,z);
        auto now=before;unsigned stable=0;uint32_t previous=before.blocks;
        for(unsigned i=0;i<120&&!cancel253();++i){
            sceKernelDelayThread(20000);now=music.audit260();
            if(now.lastId==expected&&now.blocks>previous)++stable;
            previous=now.blocks;if(stable>=8)break;
        }
        const bool ok=stable>=8&&now.errors==before.errors&&now.lastId==expected;
        reportIo.print(f,"%d,%d,%d,%u,%u,%u,%s\n",z,expected,now.lastId,unsigned(now.blocks-before.blocks),unsigned(now.errors-before.errors),unsigned((sceKernelGetSystemTimeWide()-start)/1000),ok?"pass":cancel253()?"cancelled":"investigate");reportIo.flush(f);
    };
    trial(-1);
    if(access("data/opening274.pcm",R_OK)==0&&!cancel253())trial(-2);
    else reportIo.print(f,"-2,2,0,0,0,0,blocked_missing_opening\n");
    for(unsigned i=0;i<43&&!cancel253();++i){const unsigned z=zones[i];if(z<128&&!seen[z]){seen[z]=true;trial(int(z));}}
    if(!cancel253()&&!seen[23])trial(23);
    music.stop();reportIo.close(f);
}
}
#endif
