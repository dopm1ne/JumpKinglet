#pragma once
#include "adpcm_decoder.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace adpcm12 {
// Four encoded blocks (~8 KiB). Read-ahead changes neither decoded sample
// order nor output queue latency. Reset whenever the owning stream seeks.
class ReadAhead {
    static constexpr unsigned blocks=4;
    std::array<uint8_t,blocks*blockBytes> data_{};
    unsigned next_=0,count_=0;
public:
    void reset(){next_=count_=0;}
    template<class Read>
    const uint8_t* next(uint32_t remainingFrames,Read&& read){
        if(!remainingFrames)return nullptr;
        if(next_==count_){
            reset();
            const unsigned n=std::min(blocks,static_cast<unsigned>(1u+(remainingFrames-1)/frames));
            if(!read(data_.data(),std::size_t(n)*blockBytes))return nullptr;
            count_=n;
        }
        return data_.data()+std::size_t(next_++)*blockBytes;
    }
};
} // namespace adpcm12
