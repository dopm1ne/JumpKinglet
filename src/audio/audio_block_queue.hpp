#pragma once
#include <array>
#include <atomic>
#include <cstdint>
// Exactly one producer and one consumer. No locks, allocation or overwritten
// unread slots. Unsigned sequence subtraction remains valid across wrap.
template<class T,unsigned N> class AudioBlockQueue {
    static_assert(N>0 && (N&(N-1))==0,"power-of-two capacity");
    std::array<T,N> slots_{};
    std::atomic<unsigned> write_{0},read_{0};
public:
    bool tryPush(const T& value){
        const auto w=write_.load(std::memory_order_relaxed);
        if(w-read_.load(std::memory_order_acquire)>=N)return false;
        slots_[w&(N-1)]=value;
        write_.store(w+1,std::memory_order_release);return true;
    }
    bool tryPop(T& value){
        const auto r=read_.load(std::memory_order_relaxed);
        if(r==write_.load(std::memory_order_acquire))return false;
        value=slots_[r&(N-1)];
        read_.store(r+1,std::memory_order_release);return true;
    }
    // Consumer only; producer cannot withdraw published items.
    unsigned available()const{
        return write_.load(std::memory_order_acquire)-read_.load(std::memory_order_relaxed);
    }
};
