#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace file_io {
// A reader announces its priority before attempting to own one read syscall.
// Higher-priority waiters take precedence at the next chunk boundary. There is
// no allocation, spin while holding the gate, or lock across a complete file.
enum class Priority : unsigned { Audio, Demand, Prefetch };
// A submitted speculative read can become a synchronous dependency. Promote
// it at the next chunk boundary without ever taking priority over audio.
struct ReadHint {
    Priority initial;
    const std::atomic<bool>* urgent=nullptr;
    constexpr ReadHint(Priority p,const std::atomic<bool>* flag=nullptr):initial(p),urgent(flag){}
    Priority current()const{return initial==Priority::Prefetch&&urgent&&urgent->load(std::memory_order_acquire)?Priority::Demand:initial;}
};
class PriorityGate {
    std::array<std::atomic<unsigned>,3> waiting_{};
    std::atomic<unsigned> owned_{0};
    std::array<std::atomic<unsigned>,3> contended_{};
public:
    PriorityGate()=default;
    PriorityGate(const PriorityGate&)=delete;
    void arrive(Priority p){waiting_[unsigned(p)].fetch_add(1,std::memory_order_acq_rel);}
    bool tryEnter(Priority p){
        for(unsigned i=0;i<unsigned(p);++i)
            if(waiting_[i].load(std::memory_order_acquire))return false;
        unsigned free=0;
        return owned_.compare_exchange_strong(free,1,std::memory_order_acq_rel);
    }
    void depart(Priority p){waiting_[unsigned(p)].fetch_sub(1,std::memory_order_acq_rel);}
    void leave(){owned_.store(0,std::memory_order_release);}
    void recordContention(Priority p){contended_[unsigned(p)].fetch_add(1,std::memory_order_relaxed);}
    unsigned contention(Priority p)const{return contended_[unsigned(p)].load(std::memory_order_relaxed);}
};
} // namespace file_io
