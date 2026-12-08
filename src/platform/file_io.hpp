#pragma once

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstring>
#include <unistd.h>
#include "io_priority.hpp"
#if defined(JK_PSP_IO)
#include <pspuser.h>
#endif

namespace file_io {
constexpr std::size_t chunkBytes = 32768;
// Larger immutable resource reads reduce seek/read syscall overhead. Audio
// retains the established small-chunk default and its existing scheduling.
constexpr std::size_t assetChunkBytes = 65536;

// The PSP uses a single physical storage device. Coordinate only the actual
// read calls, never a whole asset or a seek-owning descriptor. A demand read
// cannot interrupt a syscall already in progress; it wins the next boundary.
#if defined(JK_PSP_IO)
inline PriorityGate readGate;
class ReadLease {
public:
    explicit ReadLease(ReadHint hint){
        auto p=hint.current();
        readGate.arrive(p);
        if(!readGate.tryEnter(p)){
            readGate.recordContention(p);
            do{
                sceKernelDelayThread(100);
                const auto next=hint.current();
                if(next!=p){readGate.arrive(next);readGate.depart(p);p=next;}
            }while(!readGate.tryEnter(p));
        }
        readGate.depart(p);
    }
    ReadLease(const ReadLease&)=delete;
    ~ReadLease(){readGate.leave();}
};
inline unsigned contention(Priority p){return readGate.contention(p);}
#else
inline unsigned contention(Priority){return 0;}
#endif

constexpr std::size_t effectiveChunk(std::size_t chunk,Priority p){
    return p==Priority::Prefetch?std::min(chunk,chunkBytes):chunk;
}
// All functions leave ownership of the descriptor with the caller.
inline ssize_t readRetry(int fd, void* data, std::size_t bytes,ReadHint priority=Priority::Demand) {
#if defined(JK_PSP_IO)
    const ReadLease lease(priority);
#else
    (void)priority;
#endif
    ssize_t count;
    do { count = read(fd, data, bytes); } while (count < 0 && errno == EINTR);
    return count;
}

inline bool readExact(int fd, void* destination, std::size_t bytes,std::size_t chunk=chunkBytes,ReadHint priority=Priority::Demand) {
    if (fd < 0 || (!destination && bytes)||!chunk||chunk>assetChunkBytes) return false;
    auto* out = static_cast<unsigned char*>(destination);
    while (bytes) {
        const auto count = readRetry(fd, out, std::min(bytes, effectiveChunk(chunk,priority.current())),priority);
        if (count <= 0) return false;
        out += count;
        bytes -= static_cast<std::size_t>(count);
    }
    return true;
}

inline bool atEnd(int fd,ReadHint priority=Priority::Demand) {
    unsigned char extra;
    return readRetry(fd, &extra, 1,priority) == 0;
}

// Reject oversized or failed reads; never write beyond the supplied capacity.
inline bool readBounded(int fd, void* destination, std::size_t capacity,
                        std::size_t& size,std::size_t chunk=chunkBytes,ReadHint priority=Priority::Demand) {
    size = 0;
    if (fd < 0 || (!destination && capacity)||!chunk||chunk>assetChunkBytes) return false;
    auto* out = static_cast<unsigned char*>(destination);
    while (size < capacity) {
        const auto count = readRetry(fd, out + size, std::min(capacity - size, effectiveChunk(chunk,priority.current())),priority);
        if (count < 0) return false;
        if (count == 0) return true;
        size += static_cast<std::size_t>(count);
    }
    return atEnd(fd,priority);
}
// Refill a caller-owned buffer, amortizing small record reads into physical
// storage chunks. No read beyond EOF, no ownership of the descriptor.
class BufferedReader {
    int fd_;
    unsigned char* buffer_;
    std::size_t capacity_,at_=0,end_=0,bytes_=0;
    ReadHint hint_;
    bool error_=false;
    bool refill(){
        if(error_)return false;
        const auto got=readRetry(fd_,buffer_,effectiveChunk(capacity_,hint_.current()),hint_);
        if(got<0){error_=true;return false;}
        at_=0;end_=static_cast<std::size_t>(got);bytes_+=end_;
        return end_!=0;
    }
public:
    BufferedReader(int fd,void* buffer,std::size_t capacity,ReadHint hint):
        fd_(fd),buffer_(static_cast<unsigned char*>(buffer)),capacity_(capacity),hint_(hint),
        error_(fd<0||!buffer||!capacity||capacity>assetChunkBytes){}
    bool exact(void* dst,std::size_t bytes){
        if(error_||(!dst&&bytes))return false;
        auto* out=static_cast<unsigned char*>(dst);
        while(bytes){
            if(at_==end_&&!refill())return false;
            const auto n=std::min(bytes,end_-at_);
            std::memcpy(out,buffer_+at_,n);at_+=n;out+=n;bytes-=n;
        }
        return true;
    }
    bool end(){return !error_&&at_==end_&&!refill()&&!error_;}
    std::size_t bytesRead()const{return bytes_;}
};
} // namespace file_io
