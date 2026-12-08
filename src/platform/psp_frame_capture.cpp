#include "psp_frame_capture.hpp"
#include "screenshot_png.hpp"
#include "performance_probe.hpp"

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <pspdisplay.h>
#include <pspge.h>
#include <pspgu.h>
#include <pspuser.h>
#include <unistd.h>

namespace psp_capture {

// A/B test: identical local simulation, no mutations of the live player, inventory or save.
// Hash and capture the same explicit GE readback, not stale emulated VRAM.
// All callers are diagnostic snapshots outside timed render windows.
alignas(64) static uint16_t pixels254[512*272];
static const volatile uint16_t* readDisplayed(unsigned int* commandList){
    void* ptr=nullptr;int stride=0,fmt=0;
    if(sceDisplayGetFrameBuf(&ptr,&stride,&fmt,PSP_DISPLAY_SETBUF_IMMEDIATE)<0||!ptr||stride!=512||fmt!=GU_PSM_5650)return nullptr;
    const uintptr_t addr=reinterpret_cast<uintptr_t>(ptr)&~uintptr_t(0x40000000);
    const uintptr_t base=reinterpret_cast<uintptr_t>(sceGeEdramGetAddr());
    if(addr!=base&&addr!=base+perf212::frameBytes)return nullptr;
    // Explicit GE transfer forces a GPU-to-RAM readback on emulators that defer VRAM writes.
    std::fill_n(pixels254,512*272,uint16_t(0xF81F));
    sceKernelDcacheWritebackInvalidateRange(pixels254,sizeof(pixels254));
    sceGuStart(GU_DIRECT,commandList);
    sceGuCopyImage(GU_PSM_5650,0,0,480,272,512,reinterpret_cast<void*>(addr),0,0,512,pixels254);
    sceGuFinish();sceGuSync(GU_SYNC_FINISH,GU_SYNC_WHAT_DONE);
    sceKernelDcacheInvalidateRange(pixels254,sizeof(pixels254));
    const auto* px=reinterpret_cast<const volatile uint16_t*>(pixels254);
    bool changed254=false;for(int y=0;y<272&&!changed254;++y)for(int x=0;x<480;x+=17)if(px[y*512+x]!=0xF81F){changed254=true;break;}
    if(!changed254)return nullptr; // never silently return an untouched staging buffer
    return px;
}
uint32_t frameHash(unsigned int* commandList, int left, int width){
    if(left<0||width<=0||left>=480||width>480-left)return 0;
    const auto* px=readDisplayed(commandList);if(!px)return 0;
    uint32_t h=2166136261u;
    for(int y=0;y<272;++y)for(int x=left;x<left+width;++x)h=(h^px[y*512+x])*16777619u;
    return h?h:1;
}
bool writeRgb565(unsigned int* commandList, const char* path){
    const auto* px=readDisplayed(commandList);if(!px)return false;
    int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);if(fd<0)return false;
    // 16 scanlines per write instead of 272 tiny writes to the Memory Stick.
    alignas(64) static uint16_t rows[16*480];bool ok=true;
    for(int y=0;y<272&&ok;y+=16){const int count=std::min(16,272-y);
        for(int j=0;j<count;++j)for(int x=0;x<480;++x)rows[j*480+x]=px[(y+j)*512+x];
        const char* p=reinterpret_cast<const char*>(rows);size_t left=size_t(count)*480*sizeof(uint16_t);
        while(left){auto n=write(fd,p,left);if(n<0&&errno==EINTR)continue;if(n<=0){ok=false;break;}p+=n;left-=size_t(n);}}
    if(close(fd)!=0)ok=false;
    if(!ok)unlink(path);
    return ok;
}

bool writePng(unsigned int* commandList,const char* path){
    const auto* px=readDisplayed(commandList);if(!px)return false;
    const int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);if(fd<0)return false;
    auto sink=[&](const uint8_t* p,size_t left){
        while(left){const auto n=write(fd,p,left);if(n<0&&errno==EINTR)continue;
            if(n<=0)return false;
            p+=n;left-=size_t(n);
        }
        return true;
    };
    bool ok=screenshot::png(sink,px,480,272,512);
    if(close(fd)!=0)ok=false;
    if(!ok)unlink(path);
    return ok;
}

} // namespace psp_capture
