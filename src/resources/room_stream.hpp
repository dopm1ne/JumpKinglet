#pragma once

#include "asset_pack.hpp"
#include "stream_slot_policy.hpp"
#include "worker_thread.hpp"
#include "file_reader.hpp"
#include <fcntl.h>
#include <array>
#include <new>

// Two fixed room slots plus an optional third. The game thread owns indices;
// the worker writes only the pending slot. The caller synchronizes the GE
// before acquire/predict and must clear before switching or closing the pack.
class RoomStream {
    struct Slot {
        alignas(64) std::array<uint16_t, assets::pagePixels> bg, fg;
        int room = -1;
    };
    std::array<Slot, 2> base_;
    Slot* extra_ = nullptr;
    SceUID extraId_ = -1;
    int capacity_ = 2;
    SingleJobWorker worker_;
    const assets::Pack* pack_ = nullptr;
    std::atomic<bool> urgent_{false};
    resources::PromotableReader prefetch_{-1,&urgent_}; // independent seek state
    const assets::Pack* prefetchPack_=nullptr;
    int pending_ = -1, target_ = -1, current_ = -1;
    bool success_ = false, async_ = false;
    unsigned hits_ = 0, misses_ = 0, prefetches_ = 0, matchingWaits_=0, unrelatedBypasses_=0;

    Slot& slotAt(int i) { return i == 2 ? *extra_ : base_[i]; }
    const Slot& slotAt(int i) const { return i == 2 ? *extra_ : base_[i]; }

    static bool readSlot(const assets::Pack& pack,assets::Reader reader,int room,Slot& slot){
        if(!pack.readRoom12(reader,room,slot.bg.data(),slot.fg.data()))return false;
        sceKernelDcacheWritebackRange(slot.bg.data(),sizeof(slot.bg));
        if(pack.roomInfo[room].foreground)sceKernelDcacheWritebackRange(slot.fg.data(),sizeof(slot.fg));
        return true;
    }
    bool independent(const assets::Pack& pack)const{return prefetch_.fd>=0&&prefetchPack_==&pack;}
    static void readJob(void* ptr) {
        auto& self=*static_cast<RoomStream*>(ptr);
        auto reader=self.pack_->reader;
        if(self.independent(*self.pack_))reader={&self.prefetch_,resources::readPromotableAt,reader.size};
        else if(reader.read==resources::readExactAt)reader.read=resources::readPrefetchAt;
        self.success_=readSlot(*self.pack_,reader,self.target_,self.slotAt(self.pending_));
    }

    void complete(bool wait) {
        if (pending_ < 0) return;
        if (worker_.busy()) {
            if (wait) {urgent_.store(true,std::memory_order_release);worker_.wait();}
            else if (!worker_.poll()) return;
        }
        slotAt(pending_).room = success_ ? target_ : -1;
        pending_ = target_ = -1;
    }

    int lookup(int room) const {
        if (room < 0) return -1;
        for (int i = 0; i < capacity_; ++i)
            if (i != pending_ && slotAt(i).room == room) return i;
        return -1;
    }

    int victim(int room,int protectedRoom=-1,bool demand=false) const {
        std::array<int, 3> ids{-1, -1, -1};
        for (int i = 0; i < capacity_; ++i) ids[i] = slotAt(i).room;
        return demand?streaming::demandVictim(ids,capacity_,current_,pending_,room):
            streaming::roomVictim(ids,capacity_,current_,pending_,room,protectedRoom);
    }

    bool start(const assets::Pack& pack, int room,int protectedRoom) {
        if (room < 0 || room >= pack.world.roomCount) return false;
        const int i = victim(room,protectedRoom);
        if (i < 0) return false;
        pack_ = &pack;
        pending_ = i;
        target_ = room;
        slotAt(i).room = -1;
        success_ = false;
        urgent_.store(false,std::memory_order_release);
        if (worker_.submit(readJob, this)) return true;
         pending_ = target_ = -1;
        return false;
    }

public:
    bool init() {
        shutdown();
        // Preserve the four-MiB reserve; the optional slot is not required.
        const auto freeBytes=sceKernelTotalFreeMemSize();
        const auto largest=sceKernelMaxFreeMemSize();
        if (freeBytes>0&&largest>0&&streaming::optionalSlotFits(
                static_cast<std::size_t>(freeBytes),static_cast<std::size_t>(largest),sizeof(Slot))) {
            extraId_ = sceKernelAllocPartitionMemory(2, "JK optional room", PSP_SMEM_Low,
                                                    sizeof(Slot), nullptr);
            if (extraId_ >= 0) {
                void* address = sceKernelGetBlockHeadAddr(extraId_);
                if (address && reinterpret_cast<uintptr_t>(address) % alignof(Slot) == 0) {
                    extra_ = new(address) Slot;
                    capacity_ = 3;
                } else {
                    sceKernelFreePartitionMemory(extraId_);
                    extraId_ = -1;
                }
            }
        }
        async_ = worker_.init("JK room IO", 0x30);
        return async_;
    }

    void clear() {
        complete(true);
        for (int i = 0; i < capacity_; ++i) slotAt(i).room = -1;
        current_ = -1;
        pack_ = nullptr;
    }

    // Change only after joining pending work. The validated immutable pack
    // remains the authority for offsets; the second open owns its seek state.
    void setPrefetchFile(const assets::Pack& pack,const char* path){
        clear();
        if(prefetch_.fd>=0)close(prefetch_.fd);
        prefetch_.fd=-1;prefetchPack_=nullptr;
        if(!path)return;
        const int fd=open(path,O_RDONLY);
        if(fd<0)return;
        if(lseek(fd,0,SEEK_END)!=static_cast<off_t>(pack.reader.size)){close(fd);return;}
        prefetch_.fd=fd;prefetchPack_=&pack;
    }
    void shutdown() {
        clear();
        if(prefetch_.fd>=0)close(prefetch_.fd);
        prefetch_.fd=-1;prefetchPack_=nullptr;
        worker_.close();
        async_ = false;
        if (extraId_ >= 0) {
            extra_->~Slot();
            sceKernelFreePartitionMemory(extraId_);
            extraId_ = -1;
            extra_ = nullptr;
            capacity_ = 2;
        }
    }

    unsigned capacity() const { return static_cast<unsigned>(capacity_); }

    bool acquire(const assets::Pack& pack, int room, const uint16_t*& bg,
                 const uint16_t*& fg, bool& changed) {
        bg = fg = nullptr;
        changed = false;
        if (room < 0 || room >= pack.world.roomCount) return false;
        complete(false);
        int i = lookup(room);
        const bool different = current_ < 0 || slotAt(current_).room != room;
        if (i >= 0) {
            ++hits_;
        } else {
            ++misses_;
            // Matching work is worth joining. Unrelated work on an independent
            // descriptor is not: use a free slot (or the synchronized old active slot).
            const bool matching=streaming::matchingPrediction(pending_,target_,room);
            if(matching)++matchingWaits_;
            if(pending_>=0&&!matching&&independent(pack))++unrelatedBypasses_;
            if(!independent(pack)||matching){
                complete(true);
                i=lookup(room);
            }
            if(i<0){
                i=victim(room,-1,true);
                if(i<0)return false;
                auto& slot=slotAt(i);
                slot.room=-1;
                if(!readSlot(pack,pack.reader,room,slot))return false;
                slot.room=room;
            }
        }
        if (i < 0) return false;
        current_ = i;
        bg = slotAt(i).bg.data();
        fg = pack.roomInfo[room].foreground ? slotAt(i).fg.data() : nullptr;
        changed = different;
        return true;
    }

    void predict(const assets::Pack& pack, int room, int vy, int localY) {
        const int direction = vy > 0 ? 1 : vy < 0 ? -1 :
            localY >= assets::pageTop * platformer::unit ? 1 : -1;
        predictDirection(pack, room, direction);
    }

    void predictDirection(const assets::Pack& pack, int room, int direction,
                          bool allowOpposite = true) {
        complete(false);
        if (!async_ || pending_ >= 0 || (direction != 1 && direction != -1)) return;
        if (room < 0 || room >= pack.world.roomCount) return;
        const int candidates[] = {room + direction,
            capacity_ == 3 && allowOpposite ? room - direction : -1};
        for (int candidate : candidates) {
            if (candidate < 0 || candidate >= pack.world.roomCount || lookup(candidate) >= 0)
                continue;
            // Filling the opposite neighbor must never evict the already
            // cached forward neighbor (otherwise prediction can ping-pong).
            if (start(pack,candidate,candidate==candidates[1]?candidates[0]:-1)) ++prefetches_;
            break;
        }
    }

    unsigned hits() const { return hits_; }
    unsigned misses() const { return misses_; }
    unsigned prefetches() const { return prefetches_; }
    unsigned matchingWaits()const{return matchingWaits_;}
    unsigned unrelatedBypasses()const{return unrelatedBypasses_;}
    bool independentReader()const{return prefetch_.fd>=0;}
};
