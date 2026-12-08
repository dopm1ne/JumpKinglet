#pragma once
#include "texture_palette.hpp"
#include "worker_thread.hpp"
#include "file_io.hpp"
#include "stream_slot_policy.hpp"
#include <pspuser.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

// Main-thread ownership of active/pending indices. Worker touches only its
// assigned slot, and the previous GU list must be finished before load/clear.
class IndexedRoomStream {
    struct Slot {
        SceUID id=-1;
        uint8_t* bytes=nullptr;
        clut231::Header h{};
        size_t size=0,capacity=0;
        int screen=-1;
        bool valid=false;
    };
    // Physical 0.90 had zero CLUT misses with two slots; the 0.91 third
    // slot and opposite speculation caused seven misses on reversals.
    Slot slots_[2];
    std::atomic<bool> urgent_{false};
    SingleJobWorker worker_;
    int cap_=0,current_=-1,pending_=-1,target_=-1;
    bool async_=false;
    bool budgetScanned_=false;
    unsigned slotBytes_=0;
    unsigned hits_=0,misses_=0,prefetches_=0;

    static bool readScreen(Slot& slot,int screen,file_io::ReadHint priority=file_io::Priority::Demand){
        slot.valid=false;slot.size=0;
        char path[64];std::snprintf(path,sizeof(path),"data/clut231-%02d.bin",screen);
        const int fd=open(path,O_RDONLY);
        if(fd<0)return false;
        size_t n=0;
        const bool ok=file_io::readBounded(fd,slot.bytes,slot.capacity,n,file_io::assetChunkBytes,priority);
        const bool closed=close(fd)==0;
        if(!ok||!closed||n<clut231::headerBytes)return false;
        std::memcpy(&slot.h,slot.bytes,sizeof(slot.h));
        if(slot.h.magic!=0x3133434au||slot.h.screen!=unsigned(screen)||
           slot.h.bytes!=n||slot.h.count<5||slot.h.count>12||
           clut231::checksum(slot.bytes+clut231::headerBytes,n-clut231::headerBytes)!=slot.h.checksum)return false;
        slot.size=n;
        sceKernelDcacheWritebackRange(slot.bytes,n);
        return true;
    }
    static void job(void* arg){
        auto& self=*static_cast<IndexedRoomStream*>(arg);
        auto& slot=self.slots_[self.pending_];
        slot.valid=readScreen(slot,self.target_,{file_io::Priority::Prefetch,&self.urgent_});
    }
    void finish(bool wait){
        if(pending_<0)return;
        if(worker_.busy()){
            if(wait){urgent_.store(true,std::memory_order_release);worker_.wait();}
            else if(!worker_.poll())return;
        }
        auto& slot=slots_[pending_];
        slot.screen=slot.valid?target_:-1;
        pending_=target_=-1;
    }
    int find(int screen)const{
        for(int i=0;i<cap_;++i)
            if(i!=pending_&&slots_[i].valid&&slots_[i].screen==screen)return i;
        return -1;
    }
    int demandVictim(int screen)const{
        std::array<int,3> ids{-1,-1,-1};
        // The worker writes valid until finish() observes completion.
        for (int i = 0; i < cap_; ++i) {
            if (i != pending_ && slots_[i].valid) ids[i] = slots_[i].screen;
        }
        return streaming::demandVictim(ids,cap_,current_,pending_,screen);
    }
    void scanBudget(){
        if(budgetScanned_)return;
        budgetScanned_=true;
        // The asset installation is immutable while the engine is running.
        // Only inspect lengths, not texture payloads, before any frame timing.
        for(int screen=1;screen<=43;++screen){
            if(!parallax19::eligible(screen))continue;
            char path[64];std::snprintf(path,sizeof(path),"data/clut231-%02d.bin",screen);
            const int fd=open(path,O_RDONLY);
            if(fd<0)continue;
            const auto bytes=lseek(fd,0,SEEK_END);
            const bool closed=close(fd)==0;
            if(bytes<0||!closed)continue;
            slotBytes_=std::max(slotBytes_,clut231::slotBytes(static_cast<size_t>(bytes)));
        }
    }
    bool addSlot(){
        scanBudget();
        if(cap_>=2||!clut231::slotFits(slotBytes_,sceKernelTotalFreeMemSize(),sceKernelMaxFreeMemSize()))return false;
        auto& s=slots_[cap_];
        s.id=sceKernelAllocPartitionMemory(2,"JK indexed cache",PSP_SMEM_Low,slotBytes_,nullptr);
        if(s.id<0)return false;
        s.bytes=static_cast<uint8_t*>(sceKernelGetBlockHeadAddr(s.id));
        if(!s.bytes||reinterpret_cast<uintptr_t>(s.bytes)%64){
            sceKernelFreePartitionMemory(s.id);s={};return false;
        }
        s.capacity=slotBytes_;
        ++cap_;return true;
    }
public:
    uint8_t* data=nullptr;
    clut231::Header header{};
    bool ready=false;
    void init(){if(cap_==0)addSlot();}
    void enablePrefetch(){
        init();
        if(cap_==1)addSlot();
        if(cap_>=2&&!async_)async_=worker_.init("JK CLUT IO",0x30);
    }
    unsigned capacity()const{return unsigned(cap_);}
    unsigned slotBytes()const{return slotBytes_;}
    unsigned hits()const{return hits_;}
    unsigned misses()const{return misses_;}
    unsigned prefetches()const{return prefetches_;}
    void clear(){
        finish(true);
        for(int i=0;i<cap_;++i){slots_[i].valid=false;slots_[i].screen=-1;}
        current_=-1;ready=false;data=nullptr;header={};
    }
    void closeRoom(){
        clear();worker_.close();async_=false;
        for(int i=0;i<cap_;++i){sceKernelFreePartitionMemory(slots_[i].id);slots_[i]={};}
        cap_=0;
    }
    bool load(const parallax19::Header* source){
        ready=false;
        if(!source||!cap_)return false;
        finish(false);
        const int screen=int(source->screen);
        int i=find(screen);
        if(i>=0)++hits_;
        else{
            ++misses_;
            if(streaming::matchingPrediction(pending_,target_,screen)){finish(true);i=find(screen);}
            if(i<0){
                // On demand only: never wait for an unrelated prediction.
                i=demandVictim(screen);
                if(i<0){finish(true);i=demandVictim(screen);}
                if(i<0)return false;
                auto& slot=slots_[i];slot.screen=-1;slot.valid=readScreen(slot,screen);
                if(!slot.valid)return false;
                slot.screen=screen;
            }
        }
        auto& slot=slots_[i];
        if(!clut231::valid(slot.h,slot.size,*source)){slot.valid=false;return false;}
        current_=i;data=slot.bytes;header=slot.h;ready=true;return true;
    }
    void predict(int screen,int direction){
        finish(false);
        if(!async_||pending_>=0||(direction!=1&&direction!=-1))return;
        const int next=screen+direction;
        if(!parallax19::eligible(next)||find(next)>=0)return;
        int i=-1;
        for(int k=0;k<cap_;++k)if(k!=current_){i=k;break;}
        if(i<0)return;
        slots_[i].valid=false;slots_[i].screen=-1;pending_=i;target_=next;
        urgent_.store(false,std::memory_order_release);
        if(worker_.submit(job,this))++prefetches_;
        else pending_=target_=-1;
    }
};
