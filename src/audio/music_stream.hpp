#pragma once
#include <pspuser.h>
#include "adpcm_decoder.hpp"
#include "adpcm_read_ahead.hpp"
#include "audio_block_queue.hpp"
#include "file_io.hpp"
#include <pspaudio.h>
#include <atomic>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

class CampaignMusic {
    static constexpr int frames=2048, fadeFrames=28672; // 650 ms at 44100 Hz
    static constexpr int menuGainPercent=35;
    enum State { Idle, Opening, OpenError, SizeError, CreateError, StartError, Reserving, ReserveError, Playing, ReadError, OutputError, Fading };
    SceUID thread_=-1;
    std::atomic<int> quit_{0}, request_{0}, state_{Idle}, error_{0}, volume_{PSP_AUDIO_VOLUME_MAX}, restart_{0};
    std::atomic<bool> diagnosticTelemetry_{false};
    bool collectingTelemetry()const{
#if JK_DEV_TOOLS
        return true;
#else
        return diagnosticTelemetry_.load(std::memory_order_relaxed);
#endif
    }
    std::atomic<uint32_t> auditBlocks260_{0},auditErrors260_{0};
    std::atomic<int> auditLastId260_{0};
    std::atomic<uint32_t> auditEmptyQueue_{0},auditLateSubmit_{0},auditPrepMax_{0},auditGapMax_{0};
    static void auditMax(std::atomic<uint32_t>& dst,uint32_t value){
        // Mixer is the sole writer; readers only take snapshots.
        if(value>dst.load(std::memory_order_relaxed))dst.store(value,std::memory_order_relaxed);
    }
    alignas(64) short buffers_[2][frames*2], a_[frames*2], b_[frames*2];
    // Candidate: separate storage/decode producer from the audio deadline.
    // Four 46 ms blocks, plus two output buffers with independent ownership.
    struct AudioBlock { short pcm[frames*2]; int id=0; unsigned epoch=0; };
    AudioBlockQueue<AudioBlock,4> queue_;
    alignas(64) short outputBuffers_[2][frames*2];
    SceUID outputThread_=-1;
    bool buffered_=false;
    std::atomic<unsigned> epoch_{0};
    std::atomic<int> producerActive_{0};
    static int outputEntry(SceSize n,void* data){
        CampaignMusic* self=nullptr;if(n!=sizeof(self)||!data)return -1;
        std::memcpy(&self,data,sizeof(self));return self->outputLoop();
    }
    bool startOutput(){
        outputThread_=sceKernelCreateThread("JK audio output",outputEntry,0x20,32*1024,PSP_THREAD_ATTR_USER,nullptr);
        if(outputThread_<0)return false;
        auto* self=this;const int rc=sceKernelStartThread(outputThread_,sizeof(self),&self);
        if(rc<0){sceKernelDeleteThread(outputThread_);outputThread_=-1;return false;}
        return true;
    }
    int outputLoop(){
        int channel=-1,slot=0;AudioBlock block{};
        uint64_t previousSubmit=0;
        while(!quit_.load(std::memory_order_acquire)){
            const unsigned queued=queue_.available();
            const bool active=producerActive_.load(std::memory_order_acquire)!=0;
            if(!queued){
                if(!active&&channel>=0){
                    if(sceAudioGetChannelRestLen(channel)>0){sceKernelDelayThread(1000);continue;}
                    sceAudioChRelease(channel);channel=-1;
                    previousSubmit=0;
                }
                sceKernelDelayThread(1000);continue;
            }
            // Initial headroom; never wait for a second block on an already
            // running hardware channel.
            if(channel<0&&queued<2&&active){sceKernelDelayThread(1000);continue;}
            if(channel<0){
                channel=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,frames,PSP_AUDIO_FORMAT_STEREO);
                if(channel<0){status(ReserveError,channel);sceKernelDelayThread(200000);continue;}
            }
            if(!queue_.tryPop(block))continue;
            if(block.epoch!=epoch_.load(std::memory_order_acquire))continue;
            std::memcpy(outputBuffers_[slot],block.pcm,sizeof(block.pcm));
            sceKernelDcacheWritebackRange(outputBuffers_[slot],sizeof(outputBuffers_[slot]));
            const bool observe=collectingTelemetry();
            if(observe){
                const uint64_t now=sceKernelGetSystemTimeWide();
                if(previousSubmit){
                    const auto gap=uint32_t(now-previousSubmit);auditMax(auditGapMax_,gap);
                    if(gap>55000)auditLateSubmit_.fetch_add(1,std::memory_order_relaxed);
                    if(sceAudioGetChannelRestLen(channel)==0)auditEmptyQueue_.fetch_add(1,std::memory_order_relaxed);
                }
                previousSubmit=now;
            }else previousSubmit=0;
            const int rc=sceAudioOutputBlocking(channel,volume_.load(std::memory_order_relaxed),outputBuffers_[slot]);
            if(rc<0){status(OutputError,rc);sceKernelDelayThread(10000);
                previousSubmit=0;
            }
            else if(observe&&collectingTelemetry()){auditLastId260_.store(block.id,std::memory_order_relaxed);auditBlocks260_.fetch_add(1,std::memory_order_release);}
            slot^=1;
        }
        if(channel>=0){for(int i=0;i<100&&sceAudioGetChannelRestLen(channel)>0;++i)sceKernelDelayThread(1000);sceAudioChRelease(channel);}
        return 0;
    }
    struct Stream {int fd=-1,id=0;bool compressed=false;uint32_t total=0,position=0,loopStart=0;int at=0,len=0;int16_t decoded[frames*2];adpcm12::ReadAhead ahead;};
    static bool exact(int fd,void* out,int bytes){return bytes>=0&&file_io::readExact(fd,out,static_cast<size_t>(bytes),file_io::chunkBytes,file_io::Priority::Audio);}
    void status(State s,int e=0){
        if((s==OpenError||s==SizeError||s==CreateError||s==StartError||s==ReserveError||s==ReadError||s==OutputError)&&collectingTelemetry())auditErrors260_.fetch_add(1,std::memory_order_relaxed);
        error_.store(e,std::memory_order_relaxed);state_.store(s,std::memory_order_release);}
    static void closeStream(Stream& s){if(s.fd>=0)close(s.fd);s.fd=-1;s.id=0;s.compressed=false;s.total=s.position=s.loopStart=0;s.at=s.len=0;s.ahead.reset();}
    static void menuLoop(Stream& s,int id){if(id!=1)return;int fd=open("data/menu13.loop",O_RDONLY);if(fd<0)return;unsigned char b[4];if(exact(fd,b,4)){uint32_t n=adpcm12::le32(b);if(n<s.total)s.loopStart=n;}close(fd);}
    bool openStream(Stream& s,int id){
        if(!id)return true;
        char path[80];int campaign=id/128-2,zone=id%128;
        if(id==1)std::snprintf(path,sizeof(path),"data/menu13.music.pcm");
        else if(id==2)std::snprintf(path,sizeof(path),"data/opening274.pcm");
        else if(campaign<0)std::snprintf(path,sizeof(path),"data/override.music.pcm");
        else if(zone>0)std::snprintf(path,sizeof(path),"data/campaign-%d-zone-%d.pcm",campaign,zone);
        else std::snprintf(path,sizeof(path),"data/campaign-%d.music.pcm",campaign);
        char compact[80];std::snprintf(compact,sizeof(compact),"%s",path);auto* dot=std::strrchr(compact,'.');if(dot)std::strcpy(dot,".jka");
        s.fd=id==2?-1:open(compact,O_RDONLY); // opening is a nonlooping PCM stream
        if(s.fd>=0){
            uint8_t h[adpcm12::headerBytes]{};
            const auto bytes=lseek(s.fd,0,SEEK_END);
            const auto count=bytes>=0&&lseek(s.fd,0,SEEK_SET)==0&&exact(s.fd,h,sizeof(h))
                ?adpcm12::frameCount(h,static_cast<uint64_t>(bytes)):0;
            if(count){s.compressed=true;s.total=count;s.id=id;menuLoop(s,id);return true;}
            closeStream(s);
        }
        s.fd=open(path,O_RDONLY);if(s.fd<0){status(OpenError,errno);return false;}
        const auto bytes=lseek(s.fd,0,SEEK_END);
        const auto count=bytes>=0?adpcm12::pcmFrameCount(static_cast<uint64_t>(bytes)):0;
        if(!count||lseek(s.fd,0,SEEK_SET)!=0){closeStream(s);status(SizeError,errno);return false;}
        s.id=id;s.total=count;menuLoop(s,id);return true;
    }
    static bool fill(Stream& s,short* buf){
        if(s.fd<0){std::memset(buf,0,frames*4);return true;}
        // The opening cue plays once, not as a looping zone track.
        if(s.id==2){
            const unsigned count=std::min<uint32_t>(frames,s.total-s.position);
            std::memset(buf,0,frames*4);
            if(count&&!exact(s.fd,buf,int(count*4)))return false;
            s.position+=count;return true;
        }
        if(s.compressed){int written=0;while(written<frames){if(s.at==s.len){bool wrap=s.position==s.total;if(s.position==s.total){const off_t off=16+off_t(s.loopStart/frames)*adpcm12::blockBytes;if(lseek(s.fd,off,SEEK_SET)!=off)return false;s.position=s.loopStart/frames*frames;s.at=0;s.ahead.reset();}const auto* block=s.ahead.next(s.total-s.position,[&](void* dest,size_t bytes){return exact(s.fd,dest,int(bytes));});if(!block||!adpcm12::decode(block,s.decoded))return false;s.at=0;s.len=int(std::min<uint32_t>(frames,s.total-s.position));s.position+=s.len;if(wrap)s.at=int(s.loopStart%frames); }
            int n=std::min(frames-written,s.len-s.at);std::memcpy(buf+written*2,s.decoded+s.at*2,n*4);written+=n;s.at+=n;}return true;}
        auto* p=reinterpret_cast<unsigned char*>(buf);int n=0;bool rewound=false;
        while(n<frames*4){auto got=file_io::readRetry(s.fd,p+n,frames*4-n,file_io::Priority::Audio);if(got<0){if(errno==EINTR)continue;return false;}if(!got){const off_t off=off_t(s.loopStart)*4;if(rewound||lseek(s.fd,off,SEEK_SET)!=off)return false;rewound=true;}else{n+=int(got);rewound=false;}}
        return true;
    }
    static int entry(SceSize n,void* data){CampaignMusic* self=nullptr;if(n!=sizeof(self)||!data)return -1;std::memcpy(&self,data,sizeof(self));return self->play();}
    int play(){
        int channel=-1,slot=0,fade=fadeFrames,rejected=-1;Stream old{},next{};
        AudioBlock block{};
        uint64_t previousSubmit=0;
        while(!quit_.load(std::memory_order_acquire)){
            const bool observe=collectingTelemetry();
            const auto preparationStart=observe?sceKernelGetSystemTimeWide():0;
            int want=request_.load(std::memory_order_acquire);
            if(restart_.exchange(0)){if(buffered_)epoch_.fetch_add(1,std::memory_order_release);closeStream(old);closeStream(next);fade=fadeFrames;rejected=-1;
                previousSubmit=0;
            }
            if(want!=rejected)rejected=-1;
            if(fade==fadeFrames&&want!=old.id&&want!=rejected){
                status(Opening);if(openStream(next,want)){fade=old.id?0:fadeFrames;rejected=-1;if(fade==fadeFrames){closeStream(old);old=next;next.fd=-1;closeStream(next);}}
                else rejected=want;
            }
            if(!old.id&&fade==fadeFrames){
                if(buffered_)producerActive_.store(0,std::memory_order_release);
                previousSubmit=0;
                if(channel>=0){for(int i=0;i<100&&sceAudioGetChannelRestLen(channel)>0&&!quit_.load();++i)sceKernelDelayThread(1000);sceAudioChRelease(channel);channel=-1;}if(want==0)status(Idle);sceKernelDelayThread(20000);continue;}
            if(buffered_)producerActive_.store(1,std::memory_order_release);
            if(!buffered_&&channel<0){status(Reserving);channel=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,frames,PSP_AUDIO_FORMAT_STEREO);if(channel<0){status(ReserveError,channel);sceKernelDelayThread(200000);continue;}}
            if(!fill(old,a_)){status(ReadError,errno);rejected=old.id;closeStream(old);closeStream(next);fade=fadeFrames;continue;}
            if(old.id==1)for(auto& sample:a_)sample=short(int(sample)*menuGainPercent/100);
            if(fade<fadeFrames){
                if(!fill(next,b_)){status(ReadError,errno);rejected=next.id;closeStream(next);fade=fadeFrames;std::memcpy(buffers_[slot],a_,sizeof(a_));}
                else{if(next.id==1)for(auto& sample:b_)sample=short(int(sample)*menuGainPercent/100);for(int i=0;i<frames;++i){int w=std::min(fadeFrames,fade+i);for(int c=0;c<2;++c){int k=i*2+c;buffers_[slot][k]=short((int(a_[k])*(fadeFrames-w)+int(b_[k])*w)/fadeFrames);}}fade=std::min(fadeFrames,fade+frames);if(fade==fadeFrames){closeStream(old);old=next;next.fd=-1;closeStream(next);}status(Fading);}
            }else{std::memcpy(buffers_[slot],a_,sizeof(a_));status(Playing);}
            if(buffered_){
                if(observe)auditMax(auditPrepMax_,uint32_t(sceKernelGetSystemTimeWide()-preparationStart));
                std::memcpy(block.pcm,buffers_[slot],sizeof(block.pcm));block.id=old.id;
                block.epoch=epoch_.load(std::memory_order_relaxed);
                while(!quit_.load(std::memory_order_acquire)&&!queue_.tryPush(block))sceKernelDelayThread(1000);
                slot^=1;continue;
            }
            sceKernelDcacheWritebackRange(buffers_[slot],sizeof(buffers_[slot]));
            if(observe){
                const uint64_t now=sceKernelGetSystemTimeWide();
                auditMax(auditPrepMax_,uint32_t(now-preparationStart));
                if(previousSubmit){
                    const auto gap=uint32_t(now-previousSubmit);
                    auditMax(auditGapMax_,gap);
                    if(gap>55000) auditLateSubmit_.fetch_add(1,std::memory_order_relaxed);
                    if(sceAudioGetChannelRestLen(channel)==0) auditEmptyQueue_.fetch_add(1,std::memory_order_relaxed);
                }
                previousSubmit=now;
            }else previousSubmit=0;
            int rc=sceAudioOutputBlocking(channel,volume_.load(std::memory_order_relaxed),buffers_[slot]);if(rc<0){status(OutputError,rc);sceKernelDelayThread(10000);}
            else if(observe&&collectingTelemetry()){auditLastId260_.store(old.id,std::memory_order_relaxed);auditBlocks260_.fetch_add(1,std::memory_order_release);}
            if(rc<0)previousSubmit=0;
            slot^=1;
        }
        closeStream(old);closeStream(next);if(channel>=0){for(int i=0;i<100&&sceAudioGetChannelRestLen(channel)>0;++i)sceKernelDelayThread(1000);sceAudioChRelease(channel);}return 0;
    }
public:
    CampaignMusic()=default;CampaignMusic(const CampaignMusic&)=delete;CampaignMusic& operator=(const CampaignMusic&)=delete;
    ~CampaignMusic(){shutdown();}
    void enableBuffered(){if(thread_<0&&outputThread_<0)buffered_=true;}
    bool buffered()const{return buffered_&&thread_>=0&&outputThread_>=0;}
    void start(int campaign,int zone=0){
        if(thread_<0){if(buffered_&&outputThread_<0&&!startOutput())buffered_=false;thread_=sceKernelCreateThread("JK mixer",entry,buffered_?0x24:0x20,64*1024,PSP_THREAD_ATTR_USER,nullptr);if(thread_<0){status(CreateError,thread_);return;}auto* self=this;int rc=sceKernelStartThread(thread_,sizeof(self),&self);if(rc<0){sceKernelDeleteThread(thread_);thread_=-1;status(StartError,rc);return;}}
        request_.store((campaign+2)*128+zone,std::memory_order_release);
    }
    void menu(){start(-2,1);}
    void opening(){start(-2,2);}
    void setMuted(bool muted){volume_.store(muted?0:PSP_AUDIO_VOLUME_MAX);}
    void setVolume(int percent){volume_.store(PSP_AUDIO_VOLUME_MAX*std::clamp(percent,0,100)/100);}
    void reopen(){restart_.store(1);}
    void stop(){request_.store(0,std::memory_order_release);} // nonblocking fade to silence
    void shutdown(){quit_.store(1,std::memory_order_release);if(thread_>=0){sceKernelWaitThreadEnd(thread_,nullptr);sceKernelDeleteThread(thread_);thread_=-1;}if(outputThread_>=0){sceKernelWaitThreadEnd(outputThread_,nullptr);sceKernelDeleteThread(outputThread_);outputThread_=-1;}}
    void setDiagnosticTelemetry(bool enabled){diagnosticTelemetry_.store(enabled,std::memory_order_relaxed);}
    struct Audit260 {uint32_t blocks,errors;int request,lastId;uint32_t emptyQueue,lateSubmit,prepMaxUs,gapMaxUs;};
    Audit260 audit260()const{return {auditBlocks260_.load(std::memory_order_acquire),auditErrors260_.load(std::memory_order_relaxed),request_.load(std::memory_order_acquire),auditLastId260_.load(std::memory_order_relaxed),auditEmptyQueue_.load(std::memory_order_relaxed),auditLateSubmit_.load(std::memory_order_relaxed),auditPrepMax_.load(std::memory_order_relaxed),auditGapMax_.load(std::memory_order_relaxed)};}
    void describe(char* out,unsigned size,bool spanish)const {
        static constexpr const char* en[]={"Off","Opening","Open error","Size error","Thread error",
            "Start error","Reserving channel","Channel error","Playing","Read error","Output error","Fading"};
        static constexpr const char* es[]={"Apagada","Abriendo","Error de apertura","Tamaño inválido",
            "Error de hilo","Error al iniciar","Reservando canal","Error de canal","En reproducción",
            "Error de lectura","Error de salida","Fundido"};
        const auto state=state_.load(std::memory_order_acquire);
        std::snprintf(out,size,"%s: %s %08X",spanish?"Música":"Music",spanish?es[state]:en[state],
                      unsigned(error_.load(std::memory_order_relaxed)));
    }
};
