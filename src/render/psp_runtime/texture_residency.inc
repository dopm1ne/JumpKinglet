// Private implementation fragment. Included once inside psp_main.cpp's anonymous namespace.
// Keep include order; shared state has translation-unit lifetime.
// Texture residency, DMA, indexed caches and ending resources.

static int texMode212=-1;
static unsigned perfUploads212=0;
static uint32_t perfUploadUs212=0;
// Candidate remains opt-in until a native transition and fidelity audit passes.
static bool dmaUpload284=false;
static unsigned dmaOk284=0,dmaFallback284=0;
static void uploadVram284(void* dest,const void* source,size_t bytes,bool coherent=false){
    auto* uncached=reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(dest)|uintptr_t(0x40000000));
    if(dmaUpload284){
        if(bytes>=64 && !((reinterpret_cast<uintptr_t>(dest)|reinterpret_cast<uintptr_t>(source)|bytes)&63u)){
            if(!coherent)sceKernelDcacheWritebackRange(source,bytes);
            if(sceDmacMemcpy(dest,source,bytes)==0){++dmaOk284;return;}
        }
        ++dmaFallback284;
    }
    std::memcpy(uncached,source,bytes);
}
static render_cache::VramPages vram212;
static bool endingVramEnabled=false; // integrated candidate only
static void uploadMeasured212(void* dest,const void* source,size_t bytes){
    const auto start=sceKernelGetSystemTimeWide();
    // Room/raw/indexed streams publish only after cache writeback; immutable
    // published sources do not need another full cache sweep before DMA.
    uploadVram284(dest,source,bytes,true);
    perfUploadUs212+=uint32_t(sceKernelGetSystemTimeWide()-start);
    ++perfUploads212;
}
static const uint16_t* vramPage212(unsigned i,const uint16_t* pixels,unsigned skip=0){
    return (perfMode212&4)?vram212.get(i,pixels,skip):pixels;
}
// Experiment only: skip a whole RGBA4444 half if every texel is fully transparent.
// Cache only while the source is resident; previous GE list is already synchronized.
struct EmptyHalves230 {
    const uint16_t* source[2]{}; unsigned mask[2]{}; int room=-1;
    void prepare(int r,bool reload,const uint16_t* mid,const uint16_t* front){
        if(!(perfMode212&8))return;
        if(reload||r!=room){room=r;source[0]=source[1]=nullptr;mask[0]=mask[1]=0;}
        const uint16_t* p[]={mid,front};
        for(unsigned i=0;i<2;++i)if(p[i]!=source[i]){
            source[i]=p[i];mask[i]=p[i]?perf230::emptyHalves(p[i]):0;
        }
    }
};
static EmptyHalves230 empty230;
static unsigned skipped230=0;
static uint32_t prep230=0, scene230=0;
static void extraFlush212(){if(!(perfMode212&1))sceGuTexFlush();}

static ParallaxStream scroll19;
// The fixed-buffer cache publishes only validated, completed worker reads.
static IndexedRoomStream clutRoom231;
static unsigned clutBinds231=0;
static content240::Ending ending232;
static const cinematic257::preview::Data* liveActor259=nullptr;
static const cinematic257::sky::Data* liveSky259=nullptr;
static SceUID liveActorBlock259=-1,liveSkyBlock259=-1;
static const cinematic_wear::Data* liveWear291=nullptr;
static SceUID liveWearBlock291=-1;
static unsigned endingWearDraws291[2]{};
static unsigned availableEndingWear291(){return liveWear291?cinematic_wear::all:0u;}
static bool observedEndingReady259(){return liveActor259&&liveSky259;}
// Startup sidecar reads already write back the immutable sky arrays. Do not
// repeat the cache sweep for the two large opening uploads; foreground and
// any other sources retain the normal conservative upload path.
static void uploadEnding91(void* dest,const void* source,size_t bytes){
    const bool coherent=liveSky259&&(source==liveSky259->background||source==liveSky259->midground);
    const auto start=sceKernelGetSystemTimeWide();
    uploadVram284(dest,source,bytes,coherent);
    perfUploadUs212+=uint32_t(sceKernelGetSystemTimeWide()-start);++perfUploads212;
}
alignas(64) static uint32_t endingAtlas240[256*128];
// Immutable aligned sidecars, populated at boot only. 3*256KiB for regular frames,
// 3*128KiB for ending layers. No reallocations while GE reads.
alignas(64) static uint32_t outfitArt251[3][256*256];
alignas(64) static uint32_t endingOutfit251[3][256*128];
static bool outfitReady251[3]{},endingOutfitReady251[3]{};
static bool endingArt240=false;
static bool endingMusic240=false;
static bool victorySaveError240=false;
static unsigned alphaSkips232=0, occlusionSkips232=0, clippedPixels232=0, stateHits232=0, residentBytes232=0;
static const void* resident232[12]{};
static const void* lastPalette232=nullptr; static const void* lastIndices232=nullptr;
static int lastPaletteFormat232=-1,lastPaletteBits232=0,lastW232=0,lastH232=0,lastTbw232=0;
static void resetTex232(){texMode212=-1;lastPalette232=lastIndices232=nullptr;lastPaletteFormat232=-1;lastPaletteBits232=0;lastW232=lastH232=lastTbw232=0;}
static bool residencyReadback233=true;
static void prepareVram232(){
    residencyReadback233=true;
    for(auto& p:resident232)p=nullptr;
    residentBytes232=0;
    if(!(perfMode212&perf232::residency)||!clutRoom231.ready||!vram212.available())return;
    // Reuse slots 0 and 1 (original background/mid are not sampled by the CLUT path).
    // Slot 2 stays reserved for the original foreground. No expanded eDRAM assumption.
    constexpr size_t cap=2*perf212::pageBytes;size_t used=0;
    for(unsigned j=0;j<clutRoom231.header.count;++j){unsigned i=(j+4)%clutRoom231.header.count;const auto& e=clutRoom231.header.e[i];
        for(unsigned k=0;k<clutRoom231.header.count;++k)if(resident232[k]&&clutRoom231.header.e[k].indices==e.indices&&clutRoom231.header.e[k].bytes==e.bytes){resident232[i]=resident232[k];break;}
        if(resident232[i])continue;
        used=perf232::aligned64(used);if(!perf232::fits(used,e.bytes,cap))continue;
        auto* dst=reinterpret_cast<uint8_t*>(vram212.slot(0))+used;
        auto* uncached=reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(dst)|uintptr_t(0x40000000));
        uploadMeasured212(dst,clutRoom231.data+e.indices,e.bytes);
        if(diag222){const auto* a=static_cast<const volatile uint8_t*>(uncached);const auto* b=clutRoom231.data+e.indices;
            for(size_t off=0;off<e.bytes;off+=128){if(a[off]!=b[off]||a[std::min<size_t>(off+127,e.bytes-1)]!=b[std::min<size_t>(off+127,e.bytes-1)]){residencyReadback233=false;break;}}
            if(!residencyReadback233){for(auto& ptr:resident232)ptr=nullptr;residentBytes232=0;return;}}
        resident232[i]=dst;used+=e.bytes;residentBytes232=unsigned(used);
    }
}
// The main thread is the sole owner of CLUT and VRAM uploads. draw() finishes GE
// before returning. Never publish residency for a different room or slot.
static perf233::RoomKey clutKey233{};
static void invalidate233(){
    clutKey233={};clutRoom231.ready=false;residentBytes232=0;residencyReadback233=true;
    for(auto& p:resident232)p=nullptr;
    vram212.invalidate();resetTex232();
}
static bool prepareClut233(int screen,bool refresh){
    const auto* h=scroll19.header();const auto* pixels=scroll19.pixels();
    if(!(perfMode212&16)||!h||!pixels||h->screen!=unsigned(screen)){
        if(clutKey233.screen!=-1||clutRoom231.ready)invalidate233();
        return false;
    }
    const perf233::RoomKey key{screen,pixels,perfMode212};
    if(!refresh&&key==clutKey233)return clutRoom231.ready;
    // The preceding frame/list has completed; invalidate before overwriting storage.
    invalidate233();clutKey233=key;
    clutRoom231.init();
    if(!clutRoom231.load(h))return false;
    prepareVram232();return true;
}
// A byte-for-byte check of a native upload on real eDRAM, outside
// measured gameplay. Sources are aligned, destination is not a framebuffer.
template<size_t Bytes> static bool verifyDmaCopy284(){
    static_assert(Bytes<=perf212::pageBytes&&Bytes%64==0);
    if(!vram212.available())return false;
    alignas(64) static unsigned char sample[Bytes];
    for(size_t i=0;i<sizeof(sample);++i)sample[i]=uint8_t((i*31u)^(i>>8));
    auto* dst=vram212.slot(0);
    sceKernelDcacheWritebackRange(sample,sizeof(sample));
    if(sceDmacMemcpy(dst,sample,sizeof(sample))!=0)return false;
    const auto* uncached=reinterpret_cast<const volatile uint8_t*>(reinterpret_cast<uintptr_t>(dst)|uintptr_t(0x40000000));
    for(size_t i=0;i<sizeof(sample);++i)if(uncached[i]!=sample[i])return false;
    vram212.invalidate();return true;
}
#if JK_DEV_TOOLS
static bool verifyDma284(){return verifyDmaCopy284<perf212::pageBytes>();}
#endif
struct Cull232 {
    const parallax19::Header* header=nullptr;const uint16_t* pixels=nullptr;int room=-1;
    bool emptySheet[8]{};perf232::Rect opaque[2]{};
    void prepare(int r,bool reload,const parallax19::Header* h,const uint16_t* p){
        if(!(perfMode212&(perf232::alpha|perf232::occlusion)))return;
        if(!reload&&r==room&&h==header&&p==pixels)return;
        room=r;header=h;pixels=p;opaque[0]=opaque[1]={};std::fill_n(emptySheet,8,false);if(!h||!p)return;
        // Only skip a wholly transparent raw texture, never crop an atlas cell. Indexed textures remain unculled by alpha until equivalence is established.
        if((perfMode212&perf232::alpha)&&!(perfMode212&16u))for(unsigned i=0;i<h->count;++i){const auto& l=h->layer[i];emptySheet[i]=perf232::transparentSheet(p+l.offset/2,size_t(l.tw)*l.th);}
        if(perfMode212&perf232::occlusion){const uint16_t* mid=p+parallax19::pageBytes/2;opaque[0]=perf232::opaqueRows(mid,512,platformer::roomWidth,256);opaque[1]=perf232::opaqueRows(mid+512*256,512,platformer::roomWidth,platformer::roomHeight-256);}
    }
};
static Cull232 cull232;
static int serialKey232=-1;

// Only sampled during the untimed replay; timings are CPU submission, not isolated GE duration.
struct LayerProfile231 {unsigned draws[12]{},binds[12]{},cpu[12]{};bool active=false;};
static LayerProfile231 layerProfile231;

