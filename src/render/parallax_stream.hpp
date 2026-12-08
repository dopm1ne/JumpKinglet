#pragma once

#include "parallax.hpp"
#include "packed_tiles93.hpp"
#include "worker_thread.hpp"
#include "file_io.hpp"
#include "stream_slot_policy.hpp"
#include <fcntl.h>
#include <cstdio>

// Up to three size-scanned sidecar buffers. Worker and main thread use independent file
// descriptors; after GE synchronization the old active slot can satisfy demand.
class ParallaxStream {
    struct Slot {
        SceUID id = -1;
        uint16_t* pixels = nullptr;
        parallax19::Header h{};
        int screen = -1;
        bool valid = false;
        alignas(64) uint8_t scratch[packed93::blockBytes]{};
        alignas(64) uint8_t input[file_io::chunkBytes]{};
    };
    Slot slots_[3];
    std::size_t slotBytes_=0;
    int cap_ = 0, current_ = -1, pending_ = -1, target_ = -1;
    bool async_ = false;
    unsigned hits_=0,misses_=0,prefetches_=0,matchingWaits_=0;
    std::atomic<bool> urgent_{false};
    SingleJobWorker worker_;
    std::atomic<unsigned> packedLoads_{0},packedBytes_{0},rawLoads_{0},packedFallbacks_{0};

    bool readPacked(Slot& slot,int screen,file_io::ReadHint priority){
        char path[64];std::snprintf(path,sizeof(path),"data/parallax93-%02d.bin",screen);
        const int fd=open(path,O_RDONLY);
        if(fd<0)return false;
        file_io::BufferedReader reader(fd,slot.input,sizeof(slot.input),priority);
        uint8_t tag[4];parallax19::Header header{};
        bool ok=reader.exact(tag,sizeof(tag))&&packed93::word(tag)==packed93::magic&&
            reader.exact(&header,sizeof(header))&&std::memcmp(&header,&slot.h,sizeof(header))==0&&!(header.bytes%packed93::tileBytes);
        std::size_t at=0;
        auto* out=reinterpret_cast<uint8_t*>(slot.pixels);
        while(ok&&at<header.bytes){
            uint8_t record[8];
            if(!reader.exact(record,sizeof(record))){ok=false;break;}
            const auto stored=packed93::word(record),sum=packed93::word(record+4);
            const auto expected=std::min(packed93::blockBytes,std::size_t(header.bytes)-at);
            if(!stored||stored>expected||!reader.exact(slot.scratch,stored)||
               packed93::checksum(slot.scratch,stored)!=sum||!packed93::decode(slot.scratch,stored,out+at,expected)){ok=false;break;}
            at+=expected;
        }
        ok=ok&&at==header.bytes&&reader.end();
        if(close(fd)!=0)ok=false;
        if(ok){packedLoads_.fetch_add(1,std::memory_order_relaxed);packedBytes_.fetch_add(unsigned(reader.bytesRead()),std::memory_order_relaxed);}
        else packedFallbacks_.fetch_add(1,std::memory_order_relaxed);
        return ok;
    }

    bool readScreen(Slot& slot, int screen,std::size_t capacity,file_io::ReadHint priority=file_io::Priority::Demand) {
        char path[64];
        std::snprintf(path, sizeof(path), "data/parallax19-%02d.bin", screen);
        const int fd = open(path, O_RDONLY);
        if (fd < 0) return false;
        const bool headerOk=file_io::readExact(fd,&slot.h,sizeof(slot.h),file_io::chunkBytes,priority)&&
            parallax19::valid(slot.h,screen)&&slot.h.bytes<=capacity;
        bool complete=false;
        if(headerOk){
            // Validate the original file length even when using its derived cache.
            const auto end=lseek(fd,0,SEEK_END);
            if(end==static_cast<off_t>(sizeof(slot.h)+slot.h.bytes)){
                complete=readPacked(slot,screen,priority);
                if(!complete&&lseek(fd,sizeof(slot.h),SEEK_SET)==static_cast<off_t>(sizeof(slot.h))){
                    complete=file_io::readExact(fd,slot.pixels,slot.h.bytes,file_io::assetChunkBytes,priority)&&file_io::atEnd(fd,priority);
                    if(complete)rawLoads_.fetch_add(1,std::memory_order_relaxed);
                }
            }
        }
        const bool closed = close(fd) == 0;
        if (!complete || !closed) return false;
        sceKernelDcacheWritebackRange(slot.pixels, slot.h.bytes);
        return true;
    }
    static void job(void* ptr) {
        auto& self = *static_cast<ParallaxStream*>(ptr);
        auto& slot = self.slots_[self.pending_];
        slot.valid = self.readScreen(slot, self.target_,self.slotBytes_,{file_io::Priority::Prefetch,&self.urgent_});
    }
    void finish(bool wait) {
        if (pending_ < 0) return;
        if (worker_.busy()) {
            if (wait) {urgent_.store(true,std::memory_order_release);worker_.wait();}
            else if (!worker_.poll()) return;
        }
        slots_[pending_].screen = target_;
        pending_ = target_ = -1;
    }
    int find(int screen) const {
        for (int i = 0; i < cap_; ++i)
            if (i != pending_ && slots_[i].screen == screen) return i;
        return -1;
    }
    int victim(int screen,int protectedScreen=-1,bool demand=false) const {
        std::array<int,3> ids{-1,-1,-1};
        for(int i=0;i<cap_;++i)ids[i]=slots_[i].screen;
        return demand?streaming::demandVictim(ids,cap_,current_,pending_,screen):
            streaming::roomVictim(ids,cap_,current_,pending_,screen,protectedScreen);
    }
    void predictSlot(int i, int screen) {
        pending_ = i;
        target_ = screen;
        slots_[i].valid = false;
        slots_[i].screen = -1;
        // A failed speculative submission must not turn into frame-loop I/O.
        urgent_.store(false,std::memory_order_release);
        if (!worker_.submit(job, this)) pending_ = target_ = -1;
        else ++prefetches_;
    }
public:
    void init() {
        if (cap_) return;
        // Read file lengths once before timed frames. Header bounds still
        // protect each actual read, including truncated or replaced files.
        slotBytes_=0;
        for(int screen=1;screen<=43;++screen){
            if(!parallax19::eligible(screen))continue;
            char path[64];std::snprintf(path,sizeof(path),"data/parallax19-%02d.bin",screen);
            const int fd=open(path,O_RDONLY);
            if(fd<0)continue;
            const auto bytes=lseek(fd,0,SEEK_END);
            const bool closed=close(fd)==0;
            if(bytes>0&&closed)slotBytes_=std::max(slotBytes_,streaming::alignedPayload(std::size_t(bytes),sizeof(parallax19::Header),parallax19::limit));
        }
        if(!slotBytes_)return;
        for (int i = 0; i < 3; ++i) {
            const auto free=sceKernelTotalFreeMemSize(),largest=sceKernelMaxFreeMemSize();
            // Leave an additional 2 MiB for indexed cache and later resources
            // when considering the third raw slot.
            if(free<=0||largest<=0||!streaming::optionalSlotFits(std::size_t(free),std::size_t(largest),slotBytes_+(i==2?2u*1024u*1024u:0u)))break;
            auto& slot = slots_[i];
            slot.id = sceKernelAllocPartitionMemory(2, "JK scroll", PSP_SMEM_Low, slotBytes_, nullptr);
            if (slot.id < 0) break;
            slot.pixels = static_cast<uint16_t*>(sceKernelGetBlockHeadAddr(slot.id));
            if (!slot.pixels || reinterpret_cast<uintptr_t>(slot.pixels) % 64) {
                sceKernelFreePartitionMemory(slot.id);
                slot = {};
                break;
            }
            ++cap_;
        }
        if (cap_ > 1) async_ = worker_.init("JK scroll IO", 0x30);
    }
    void clear() {
        finish(true);
        current_ = -1;
        for (int i = 0; i < cap_; ++i) {
            slots_[i].screen = -1;
            slots_[i].valid = false;
        }
    }
    void shutdown() {
        clear();
        worker_.close();
        async_ = false;
        for (int i = 0; i < cap_; ++i) {
            sceKernelFreePartitionMemory(slots_[i].id);
            slots_[i] = {};
        }
        cap_ = 0;
    }
    // Returns whether a cache miss occurred, not whether the sidecar is valid.
    bool acquire(int screen) {
        finish(false);
        if (!cap_ || !parallax19::eligible(screen)) {
            current_ = -1;
            return false;
        }
        int i = find(screen);
        const bool stall = i < 0;
        if(stall)++misses_;else ++hits_;
        if (i < 0 && streaming::matchingPrediction(pending_, target_, screen)) {
            ++matchingWaits_;
            finish(true);
            i = find(screen);
        }
        if (i < 0) {
            i = victim(screen,-1,true);
            if (i < 0) {
                finish(true);
                i = find(screen);
                if (i < 0) i = victim(screen,-1,true);
            }
            if (i < 0) return false;
            if (slots_[i].screen != screen) {
                auto& slot = slots_[i];
                slot.valid = false;
                slot.screen = -1;
                slot.valid = readScreen(slot, screen,slotBytes_);
                // Cache negative results as before; clear/replacement permits retry.
                slot.screen = screen;
            }
        }
        current_ = i;
        return stall;
    }
    void predict(int screen, int direction) {
        finish(false);
        if (!async_ || pending_ >= 0 || (direction != 1 && direction != -1)) return;
        const int candidates[]={streaming::nextEligible(screen,direction,parallax19::eligible),
            cap_==3&&parallax19::eligible(screen)&&parallax19::eligible(screen-direction)?screen-direction:-1};
        for(int next:candidates){
            if(next<0||find(next)>=0)continue;
            const int i=victim(next,next==candidates[1]?candidates[0]:-1);
            if(i>=0)predictSlot(i,next);
            break;
        }
    }
    const parallax19::Header* header() const {
        return current_ >= 0 && slots_[current_].valid ? &slots_[current_].h : nullptr;
    }
    const uint16_t* pixels() const { return header() ? slots_[current_].pixels : nullptr; }
    int capacity() const { return cap_; }
    unsigned slotBytes()const{return unsigned(slotBytes_);}
    unsigned hits()const{return hits_;}
    unsigned misses()const{return misses_;}
    unsigned prefetches()const{return prefetches_;}
    unsigned matchingWaits()const{return matchingWaits_;}
    unsigned packedLoads()const{return packedLoads_.load(std::memory_order_relaxed);}
    unsigned packedBytes()const{return packedBytes_.load(std::memory_order_relaxed);}
    unsigned rawLoads()const{return rawLoads_.load(std::memory_order_relaxed);}
    unsigned packedFallbacks()const{return packedFallbacks_.load(std::memory_order_relaxed);}
};
