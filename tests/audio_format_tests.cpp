#include "adpcm_decoder.hpp"
#include "adpcm_read_ahead.hpp"
#include "audio_block_queue.hpp"
#include "test_check.hpp"
#include <array>
#include <cstdint>
#include <cstring>

int main(){
    using namespace adpcm12;
    std::array<uint8_t,headerBytes> header{};
    std::memcpy(header.data(),"JKAD",4);
    const auto word=[&](unsigned offset,uint32_t v){
        for(unsigned i=0;i<4;++i)header[offset+i]=static_cast<uint8_t>(v>>(8*i));
    };
    word(4,1);word(8,44100);word(12,frames+1);
    JK_CHECK(frameCount(header.data(),headerBytes+2*blockBytes)==frames+1);
    JK_CHECK(!frameCount(header.data(),headerBytes+blockBytes));
    JK_CHECK(!frameCount(header.data(),headerBytes+2*blockBytes+1));
    word(8,48000);JK_CHECK(!frameCount(header.data(),headerBytes+2*blockBytes));
    word(8,44100);word(12,0);JK_CHECK(!frameCount(header.data(),headerBytes));
    JK_CHECK(pcmFrameCount(4)==1&&pcmFrameCount(12)==3);
    JK_CHECK(!pcmFrameCount(0)&&!pcmFrameCount(5)&&!pcmFrameCount(uint64_t(1)<<34));
    std::array<uint8_t,blockBytes> block{};
    std::array<int16_t,frames*2> pcm{};
    JK_CHECK(decode(block.data(),pcm.data()));
    for(auto v:pcm)JK_CHECK(v==0);
    block[1]=128;block[4]=255;block[5]=127;
    JK_CHECK(decode(block.data(),pcm.data()));
    bool left=true;
    for(auto sample:pcm){JK_CHECK(sample==(left?-32768:32767));left=!left;}
    JK_CHECK(left);
    pcm.fill(123);block[6]=89;
    JK_CHECK(!decode(block.data(),pcm.data()));
    for(auto v:pcm)JK_CHECK(v==123);
    JK_CHECK(!decode(nullptr,pcm.data())&&!decode(block.data(),nullptr));
    ReadAhead ahead;
    unsigned reads=0,blockId=0;
    auto source=[&](uint8_t* dest,std::size_t bytes){++reads;JK_CHECK(bytes%blockBytes==0);for(std::size_t off=0;off<bytes;off+=blockBytes)std::memset(dest+off,int(blockId++),blockBytes);return true;};
    for(unsigned i=0;i<9;++i){const auto* b=ahead.next((9-i)*frames-17,source);JK_CHECK(b&&b[0]==i&&b[blockBytes-1]==i);}
    JK_CHECK(reads==3&&blockId==9&&!ahead.next(0,source));
    ahead.reset();blockId=2;JK_CHECK(ahead.next(3*frames-1,source)[0]==2);
    ahead.reset();JK_CHECK(!ahead.next(frames,[](uint8_t*,std::size_t){return false;}));
    JK_CHECK(ahead.next(frames,source)!=nullptr);
    AudioBlockQueue<unsigned,4> q;
    unsigned value=0;
    JK_CHECK(!q.tryPop(value));
    for(unsigned batch=0;batch<1000;++batch){
        for(unsigned i=0;i<4;++i)JK_CHECK(q.tryPush(batch*4+i));
        JK_CHECK(q.available()==4&&!q.tryPush(99));
        for(unsigned i=0;i<4;++i)JK_CHECK(q.tryPop(value)&&value==batch*4+i);
        JK_CHECK(q.available()==0&&!q.tryPop(value));
    }
    return 0;
}
