#if JK_DEV_TOOLS
// Ten-minute continuous native render/audio stress; synthetic scene sequence,
// never a personal save or a natural campaign completion. Battery temperature
// is the battery sensor, not a CPU junction measurement. AC state is recorded.
// Physical 2k audit: every swap, including first frame of each room.
// Synthetic placement deliberately isolates renderer/streaming from route skill.
// No report writes or progress-screen swaps within a measured pass.
static bool runPhysicalTransitions282(RuntimeAssets& c,int campaign,
                        const std::array<unsigned char,64>& zones,CampaignMusic& music,bool upwardOnly=false,bool uploadOnly=false,bool integrated=false,
                        transition_audit::Scope scope=transition_audit::Scope::Full){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag282-transitions.csv","w");
    if(!f){mark222("physical282","open_failed");return false;}
    reportIo.print(f,"arm,visit,from_screen,screen,requested_mode,actual_mode,frames,elapsed_us,missed_vblanks,first_missed,first_us,max_frame_us,max_sim_us,max_room_us,max_parallax_us,max_clut_us,max_predict_us,max_cpu_us,max_ge_us,max_gu_bytes,room_misses,room_slots,parallax_slots,clut_fallbacks,zone,audio_blocks,audio_errors,audio_empty_queue,audio_late_submit,audio_prep_max_us,audio_gap_max_us,audio_expected,audio_actual,free_kib,largest_kib,cpu_mhz,battery_pct,temp_c,clut_slots,clut_cache_hits,clut_cache_misses,clut_prefetches,physics_crossing,dma_ok,dma_fallback,max_upload_us,status\n");
    struct Visit {
        int screen=0,from=0,zone=0,cpuMHz=0,battery=0,temp=0,audioExpected=0,audioActual=0;
        unsigned requested=0,actual=0,frames=0,missed=0,firstMissed=0,firstUs=0,maxFrame=0,maxSim=0,
          maxRoom=0,maxParallax=0,maxClut=0,maxPredict=0,maxCpu=0,maxGe=0,maxGu=0,roomMisses=0,
          roomSlots=0,parallaxSlots=0,fallbacks=0,audioBlocks=0,audioErrors=0,audioEmpty=0,audioLate=0,
          audioPrep=0,audioGap=0,freeKiB=0,largestKiB=0,clutSlots=0,clutHits=0,clutMisses=0,clutPrefetches=0,physicsCrossing=0,dmaOk=0,dmaFallback=0,maxUpload=0;
        uint64_t elapsed=0;
        const char* status="not_run";
    };
    constexpr unsigned maxVisits=127;
    static std::array<Visit,maxVisits> rows;
    static std::array<Player,43> seeds;
    static std::array<Player,42> seams;
    static std::array<bool,42> seamValid;
    static std::array<Player,42> downSeams;
    static std::array<bool,42> downValid;
    auto w=c.pack.world;w.controlProfile11=profile11;w.slopeFidelity022=slopeFidelity022;
    for(int screen=1;screen<=43;++screen){
        if(!perf212::spawn(w,43-screen,seeds[screen-1])){
            reportIo.print(f,"# blocked_no_spawn_screen_%d\n",screen);reportIo.close(f);return false;
        }
        seeds[screen-1].grounded=true;
    }
    // Construct a valid airborne source state immediately before the upper
    // seam. Verify the actual physics step off the clock; no assumption that
    // this state is reachable from every preceding platform.
    seamValid.fill(false);
    if(upwardOnly){
        for(int from=1;from<43&&!cancel253();++from){
            const int room=43-from;
            const int boundary=room*roomHeight*unit-bodyHeight/2;
            for(int x=0;x<=roomWidth-width253(w)/unit&&!seamValid[from-1];++x){
                for(int dy=0;dy<=3;++dy){
                    Player p{};p.x=x*unit;p.y=boundary+dy*unit;
                    p.grounded=false;p.vy=-referenceLaunchY(35);
                    if(roomOf(p)!=room||scenePose(p).room!=room||!validBody(w,p))continue;
                    Player q=p;step(q,{},w);
                    if(roomOf(q)==room-1&&scenePose(q).room==room-1&&validBody(w,q)){
                        seams[from-1]=p;seamValid[from-1]=true;break;
                    }
                }
            }
        }
    }
    downValid.fill(false);
    if(integrated){
        for(int from=43;from>1&&!cancel253();--from){
            const int room=43-from;
            const int boundary=(room+1)*roomHeight*unit-bodyHeight/2;
            for(int x=0;x<=roomWidth-width253(w)/unit&&!downValid[from-2];++x){
                for(int dy=0;dy<=8;++dy){
                    Player p{};p.x=x*unit;p.y=boundary-dy*unit;
                    p.grounded=false;p.vy=w.physics.terminal;
                    if(roomOf(p)!=room||scenePose(p).room!=room||!validBody(w,p))continue;
                    Player q=p;step(q,{},w);
                    if(roomOf(q)==room+1&&scenePose(q).room==room+1&&validBody(w,q)){
                        downSeams[from-2]=p;downValid[from-2]=true;break;
                    }
                }
            }
        }
    }
    const auto oldMode=perfMode212;const bool oldTiming=endingTiming260,oldDiag=diag222;
    const auto oldCfg=gameSettings;const auto oldMenu=menu13;const auto oldConversation=conversation20;
    gameSettings.fps=false;gameSettings.battery=false;gameSettings.parallax=true;
    conversation20={};endingTiming260=true;
    Diagnostics hud{};Dust dust{};session09::Stats st{};
    bool stopped=false;
    const unsigned firstArm=integrated?transition_audit::firstArm(scope):upwardOnly?1u:0u;
    const unsigned endArm=integrated?transition_audit::endArm(scope):uploadOnly?2u:4u;
    unsigned completedArms=0;
    for(unsigned arm=firstArm;arm<endArm&&!stopped&&!cancel253();++arm){
        if(upwardOnly&&arm==2&&!integrated)continue;
        const unsigned visits=integrated?transition_audit::visits(arm):upwardOnly?43u:arm==3?127u:85u;
        const unsigned target=integrated?transition_audit::scopedFrames(scope,arm):arm==3?12u:arm==2?424u:120u;
        const auto route=[arm,upwardOnly,integrated](unsigned v){
            if(integrated)return transition_audit::screen(arm,v);
            if(upwardOnly)return int(v)+1;
            if(arm!=3)return v<43?int(v)+1:85-int(v);
            if(v==0)return 1;
            const int boundary=1+int((v-1)/3);
            return boundary+((v-1)%3!=1?1:0);
        };
        progress222(arm==0?"PSP AUDIT: BASELINE":arm==1?"PSP AUDIT: HYBRID":arm==2?(integrated?"PSP AUDIT: DESCENT":"PSP AUDIT: SUSTAINED"):arm==4?"PSP AUDIT: RAPID REVERSALS":upwardOnly?"PSP AUDIT: RAPID ASCENT":"PSP AUDIT: RAPID REVERSALS",arm*19,arm,integrated?5:4);
        music.stop();scroll19.clear();c.rooms.clear();invalidate233();clutRoom231.closeRoom();
        perfMode212=0;render_policy::Hybrid policy;rows.fill(Visit{});
        if(arm){
            clutRoom231.enablePrefetch();
            const bool firstBudget=arm==std::max(firstArm,1u);
            // Write once outside the timed visit sequence.
            if(FILE* budget=reportIo.open("jk-diag295-clut-budget.csv",firstBudget?"w":"a")){
                if(firstBudget)reportIo.print(budget,"arm,slots,bytes_per_slot,free_bytes,largest_bytes\n");
                reportIo.print(budget,"%u,%u,%u,%d,%d\n",arm,clutRoom231.capacity(),clutRoom231.slotBytes(),
                    int(sceKernelTotalFreeMemSize()),int(sceKernelMaxFreeMemSize()));
                reportIo.close(budget);
            }
        }
        // Disable diagnostic-only VRAM readback in the measured path, retaining
        // the same allocations, fallback and uploads as production.
        diag222=false;
        const unsigned roomHit0=c.rooms.hits(),roomMiss0=c.rooms.misses(),roomPref0=c.rooms.prefetches(),roomWait0=c.rooms.matchingWaits(),roomBypass0=c.rooms.unrelatedBypasses();
        const unsigned rawHit0=scroll19.hits(),rawMiss0=scroll19.misses(),rawPref0=scroll19.prefetches(),rawWait0=scroll19.matchingWaits();
        const unsigned ioAudio0=file_io::contention(file_io::Priority::Audio),ioDemand0=file_io::contention(file_io::Priority::Demand),ioPrefetch0=file_io::contention(file_io::Priority::Prefetch);
        const unsigned packed0=scroll19.packedLoads(),packedBytes0=scroll19.packedBytes(),raw0=scroll19.rawLoads(),fallback0=scroll19.packedFallbacks();
        unsigned done=0;int lastScreen=0,lastZone=-1;
        sceDisplayWaitVblankStart();
        uint64_t previousTime=sceKernelGetSystemTimeWide();
        auto previousV=sceDisplayGetVcount();
        for(unsigned v=0;v<visits&&!stopped;++v){
            auto& row=rows[v];done=v+1;
            const int screen=route(v);
            const int next=v+1<visits?route(v+1):screen;
            const int room=43-screen;row.screen=screen;row.from=lastScreen;lastScreen=screen;
            row.zone=zones[screen-1];row.audioExpected=(campaign+2)*128+row.zone;
            row.requested=arm?render_policy::modeForScreen(screen):0;
            row.roomSlots=c.rooms.capacity();row.parallaxSlots=unsigned(scroll19.capacity());
            const auto initialAudio=music.audit260();const auto initialMisses=c.rooms.misses();
            const auto initialClutHits=clutRoom231.hits(),initialClutMisses=clutRoom231.misses(),initialClutPrefetches=clutRoom231.prefetches();
            row.clutSlots=clutRoom231.capacity();
            const unsigned dmaStart=dmaOk284,fallbackStart=dmaFallback284;
            const bool useUp=upwardOnly&&row.from==screen-1&&row.from>=1&&seamValid[row.from-1];
            const bool useDown=integrated&&row.from==screen+1&&row.from<=43&&downValid[row.from-2];
            const bool useSeam=useUp||useDown;
            Player p=useUp?seams[row.from-1]:useDown?downSeams[row.from-2]:seeds[screen-1];AnimationPlayer anim{};
            row.status="complete";
            for(unsigned i=0;i<target;++i){
                if(cancel253()){row.status="cancelled";stopped=true;break;}
                const auto begin=sceKernelGetSystemTimeWide();
                const uint32_t uploadBefore=perfUploadUs212;
                const auto oldPlayer=p;w.tick12=st.ticks++;
                step(p,useSeam&&i==0?Input{}:perf212::input(i),w);
                if(useSeam&&i==0&&roomOf(oldPlayer)==43-row.from&&roomOf(p)==room&&scenePose(p).room==room&&validBody(w,p))row.physicsCrossing=1;
                if(scenePose(p).room!=room||!validBody(w,p)){p=seeds[screen-1];anim={};}
                anim.advance(p,c.pack,oldPlayer.x,!oldPlayer.grounded&&p.grounded,
                      oldPlayer.vx&&p.vx&&((oldPlayer.vx<0)!=(p.vx<0))&&!p.grounded);
                anim.sceneTick=i+1;
                const auto simEnd=sceKernelGetSystemTimeWide();
                if(lastZone!=row.zone){music.start(campaign,row.zone);lastZone=row.zone;}
                const auto roomStart=sceKernelGetSystemTimeWide();
                const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
                if(!c.rooms.acquire(c.pack,room,page,front,loaded)||!page){row.status="room_load_failed";stopped=true;break;}
                const auto roomEnd=sceKernelGetSystemTimeWide();
                scroll19.acquire(screen);
                const auto parallaxEnd=sceKernelGetSystemTimeWide();
                bool changed=false;
                if(arm){
                    const bool compatible=controls11::originalSprites(c.pack)&&play254&&vram212.available();
                    const unsigned wanted=policy.select(screen,compatible,true,false);
                    if(wanted!=perfMode212){perfMode212=wanted;invalidate233();empty230={};cull232={};changed=true;}
                    if(wanted&&parallax19::eligible(screen)&&(!scroll19.header()||!prepareClut233(screen,false))){
                        policy.reject();perfMode212=0;invalidate233();empty230={};cull232={};changed=true;++row.fallbacks;
                    }
                }
                row.actual=perfMode212;
                const auto clutEnd=sceKernelGetSystemTimeWide();
                // Same worker APIs as gameplay; direct the final 30 frames
                // toward the next scripted transition to exercise prediction.
                const int vy=i+30>=target&&next!=screen?(next>screen?-unit:unit):p.vy;
                const int direction=upwardOnly&&next!=screen? (next>screen?1:-1):render_policy::streamDirection(vy,p.y-room*roomHeight*unit,roomHeight*unit);
                scroll19.predict(screen,direction);
                if(arm)clutRoom231.predict(screen,direction);
                if(integrated)c.rooms.predictDirection(c.pack,room,-direction,true);
                else c.rooms.predict(c.pack,room,vy,p.y-room*roomHeight*unit);
                const auto predictEnd=sceKernelGetSystemTimeWide();
                const auto timing=draw(scenePose(p),c.pack,page,front,anim,dust,nullptr,false,false,
                    loaded||changed,hud,front!=nullptr,music,st,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();
                const auto now=sceKernelGetSystemTimeWide();const auto vb=sceDisplayGetVcount();
                const unsigned delta=unsigned(vb-previousV),missed=delta>1?delta-1:0;
                const unsigned dt=unsigned(now-previousTime);
                previousTime=now;previousV=vb;
                if(i==0){row.firstUs=dt;row.firstMissed=missed;}
                ++row.frames;row.elapsed+=dt;row.missed+=missed;
                row.maxFrame=std::max(row.maxFrame,dt);
                row.maxSim=std::max(row.maxSim,unsigned(simEnd-begin));
                row.maxRoom=std::max(row.maxRoom,unsigned(roomEnd-roomStart));
                row.maxParallax=std::max(row.maxParallax,unsigned(parallaxEnd-roomEnd));
                row.maxClut=std::max(row.maxClut,unsigned(clutEnd-parallaxEnd));
                row.maxPredict=std::max(row.maxPredict,unsigned(predictEnd-clutEnd));
                row.maxCpu=std::max(row.maxCpu,timing.cpu);row.maxGe=std::max(row.maxGe,timing.ge);
                row.maxGu=std::max(row.maxGu,timing.commandBytes);
                row.maxUpload=std::max(row.maxUpload,static_cast<unsigned>(perfUploadUs212-uploadBefore));
            }
            const auto audio=music.audit260();
            row.roomMisses=c.rooms.misses()-initialMisses;
            row.dmaOk=dmaOk284-dmaStart;row.dmaFallback=dmaFallback284-fallbackStart;
            row.clutHits=clutRoom231.hits()-initialClutHits;row.clutMisses=clutRoom231.misses()-initialClutMisses;row.clutPrefetches=clutRoom231.prefetches()-initialClutPrefetches;
            row.audioBlocks=audio.blocks-initialAudio.blocks;row.audioErrors=audio.errors-initialAudio.errors;
            row.audioEmpty=audio.emptyQueue-initialAudio.emptyQueue;row.audioLate=audio.lateSubmit-initialAudio.lateSubmit;
            row.audioPrep=audio.prepMaxUs;row.audioGap=audio.gapMaxUs;row.audioActual=audio.lastId;
            row.freeKiB=unsigned(sceKernelTotalFreeMemSize()/1024);row.largestKiB=unsigned(sceKernelMaxFreeMemSize()/1024);
            row.cpuMHz=scePowerGetCpuClockFrequencyInt();row.battery=scePowerGetBatteryLifePercent();row.temp=scePowerGetBatteryTemp();
            if(!stopped&&((row.battery>=0&&row.battery<=15)||row.temp>=45)){row.status="stopped_battery_or_temperature";stopped=true;}
        }
        diag222=oldDiag;
        // No report writes occur inside the measured arm. These counters
        // explain cache behavior without changing the established route.
        if(FILE* cache=reportIo.open("jk-diag910-cache.csv",arm==firstArm?"w":"a")){
            if(arm==firstArm)reportIo.print(cache,"arm,room_slots,independent_reader,room_hits,room_misses,room_prefetches,room_matching_waits,room_unrelated_bypasses,raw_slots,raw_slot_bytes,raw_hits,raw_misses,raw_prefetches,raw_matching_waits,clut_slots,clut_slot_bytes,free_bytes,largest_bytes\n");
            reportIo.print(cache,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",arm,c.rooms.capacity(),unsigned(c.rooms.independentReader()),c.rooms.hits()-roomHit0,c.rooms.misses()-roomMiss0,c.rooms.prefetches()-roomPref0,c.rooms.matchingWaits()-roomWait0,c.rooms.unrelatedBypasses()-roomBypass0,unsigned(scroll19.capacity()),scroll19.slotBytes(),scroll19.hits()-rawHit0,scroll19.misses()-rawMiss0,scroll19.prefetches()-rawPref0,scroll19.matchingWaits()-rawWait0,clutRoom231.capacity(),clutRoom231.slotBytes(),unsigned(sceKernelTotalFreeMemSize()),unsigned(sceKernelMaxFreeMemSize()));
            reportIo.close(cache);
        }
        if(FILE* io=reportIo.open("jk-diag920-io.csv",arm==firstArm?"w":"a")){
            if(arm==firstArm)reportIo.print(io,"arm,audio_contended,demand_contended,prefetch_contended\n");
            reportIo.print(io,"%u,%u,%u,%u\n",arm,file_io::contention(file_io::Priority::Audio)-ioAudio0,file_io::contention(file_io::Priority::Demand)-ioDemand0,file_io::contention(file_io::Priority::Prefetch)-ioPrefetch0);
            reportIo.close(io);
        }
        if(FILE* packed=reportIo.open("jk-diag930-packed.csv",arm==firstArm?"w":"a")){
            if(arm==firstArm)reportIo.print(packed,"arm,packed_loads,packed_bytes,raw_loads,invalid_packed_fallbacks\n");
            reportIo.print(packed,"%u,%u,%u,%u,%u\n",arm,scroll19.packedLoads()-packed0,scroll19.packedBytes()-packedBytes0,scroll19.rawLoads()-raw0,scroll19.packedFallbacks()-fallback0);
            reportIo.close(packed);
        }
        for(unsigned v=0;v<done;++v){
            const auto& r=rows[v];
            reportIo.print(f,"%u,%u,%d,%d,%u,%u,%u,%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u,%d,%d,%u,%u,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%s\n",
                arm,v,r.from,r.screen,r.requested,r.actual,r.frames,static_cast<unsigned long long>(r.elapsed),
                r.missed,r.firstMissed,r.firstUs,r.maxFrame,r.maxSim,r.maxRoom,r.maxParallax,r.maxClut,r.maxPredict,
                r.maxCpu,r.maxGe,r.maxGu,r.roomMisses,r.roomSlots,r.parallaxSlots,r.fallbacks,r.zone,
                r.audioBlocks,r.audioErrors,r.audioEmpty,r.audioLate,r.audioPrep,r.audioGap,r.audioExpected,r.audioActual,
                r.freeKiB,r.largestKiB,r.cpuMHz,r.battery,r.temp,r.clutSlots,r.clutHits,r.clutMisses,r.clutPrefetches,r.physicsCrossing,r.dmaOk,r.dmaFallback,r.maxUpload,r.status);
        }
        if(reportIo.flush(f)!=0){mark222("physical282","report_flush_failed");stopped=true;}
        if(!stopped&&done!=visits)stopped=true;
        if(!stopped)++completedArms;
    }
    reportIo.close(f);music.stop();diag222=oldDiag;endingTiming260=oldTiming;perfMode212=oldMode;
    gameSettings=oldCfg;menu13=oldMenu;conversation20=oldConversation;
    invalidate233();clutRoom231.closeRoom();scroll19.clear();c.rooms.clear();
    const unsigned expectedArms=endArm-firstArm-(upwardOnly&&!integrated&&!uploadOnly?1u:0u);
    return !stopped&&completedArms==expectedArms&&!cancel253();
}

static void runSustain281(RuntimeAssets& c,int campaign,const std::array<unsigned char,64>& zones,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag281-sustain.csv","w");if(!f){mark222("sustain281","open_failed");return;}
    reportIo.print(f,"frames,elapsed_ms,screen,missed_vblanks,room_load_us,max_cpu_us,max_ge_us,free_kib,largest_kib,cpu_mhz,battery_pct,battery_temp_c,ac_online,audio_blocks,audio_errors,status\n");
    const unsigned old=perfMode212;const bool oldTiming=endingTiming260;endingTiming260=true;
    constexpr unsigned target=36000,span=600;
    auto w=c.pack.world;w.parity253=true;w.slopeFidelity022=true;w.terrain12=&referenceTerrain253;w.rows=referenceTerrain253.rows[0].data();
    constexpr int screens[]={1,4,5,12,14,15,17,25,34,42,43};
    const auto started=sceKernelGetSystemTimeWide();const auto initialAudio=music.audit260();
    unsigned frames=0,missed=0,maxCpu=0,maxGe=0;uint64_t loadTotal=0;int lastScreen=1;
    const char* status="observed_complete";Diagnostics hud{};Dust dust{};
    session09::Stats st{};clutRoom231.init();
    auto report=[&](const char* state){
        const auto audio=music.audit260();
        reportIo.print(f,"%u,%llu,%d,%u,%llu,%u,%u,%u,%u,%d,%d,%d,%d,%u,%u,%s\n",
            frames,static_cast<unsigned long long>((sceKernelGetSystemTimeWide()-started)/1000),lastScreen,missed,
            static_cast<unsigned long long>(loadTotal),maxCpu,maxGe,unsigned(sceKernelTotalFreeMemSize()/1024),
            unsigned(sceKernelMaxFreeMemSize()/1024),int(scePowerGetCpuClockFrequencyInt()),int(scePowerGetBatteryLifePercent()),
            int(scePowerGetBatteryTemp()),int(scePowerIsPowerOnline()>0),unsigned(audio.blocks-initialAudio.blocks),unsigned(audio.errors-initialAudio.errors),state);
        reportIo.flush(f);
    };
    report("start");
    for(unsigned block=0;frames<target&&!cancel253();++block){
        const int battery=scePowerGetBatteryLifePercent(),temperature=scePowerGetBatteryTemp();
        if((battery>=0&&battery<=15)||temperature>=45){status="stopped_battery_or_temperature";break;}
        const int screen=screens[block%(sizeof(screens)/sizeof(*screens))],room=w.roomCount-screen;lastScreen=screen;
        perfMode212=render_policy::modeForScreen(screen);invalidate233();clutRoom231.closeRoom();
        Player seed{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
        const auto loadStart=sceKernelGetSystemTimeWide();
        if(!perf212::spawn(w,room,seed)||!c.rooms.acquire(c.pack,room,pg,fg,loaded)||!pg){status="room_load_failed";break;}
        scroll19.acquire(screen);
        if(parallax19::eligible(screen)&&(!scroll19.header()||!prepareClut233(screen,true))){status="clut_unavailable";break;}
        loadTotal+=sceKernelGetSystemTimeWide()-loadStart;
        music.start(campaign,zones[screen-1]);Player p=seed;AnimationPlayer anim{};
        // Exclude the first room load from steady-frame VBlank counts; its
        // measured latency and total wall time remain in the report.
        sceDisplayWaitVblankStart();auto prev=sceDisplayGetVcount();
        for(unsigned i=0;i<span&&frames<target&&!cancel253();++i){
            const auto oldPlayer=p;w.tick12=i;platformer::step(p,perf212::input(i),w);
            if(scenePose(p).room!=room||!validBody(w,p)){p=seed;anim={};}
            anim.advance(p,c.pack,oldPlayer.x,!oldPlayer.grounded&&p.grounded,oldPlayer.vx&&p.vx&&((oldPlayer.vx<0)!=(p.vx<0))&&!p.grounded);
            anim.sceneTick=i+1;
            auto d=draw(scenePose(p),c.pack,pg,fg,anim,dust,nullptr,false,false,i==0,hud,fg!=nullptr,music,st,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();
            const auto vb=sceDisplayGetVcount();const unsigned delta=unsigned(vb-prev);prev=vb;
            if(i>0&&delta>1)missed+=delta-1;
            maxCpu=std::max(maxCpu,d.cpu);maxGe=std::max(maxGe,d.ge);++frames;
        }
        if(frames%3600==0){report("sample");progress222("SUSTAINED HARDWARE TEST",frames*100/target,frames,target);}
    }
    if(frames!=target&&std::strcmp(status,"observed_complete")==0)status="cancelled_or_incomplete";
    report(status);reportIo.close(f);music.stop();endingTiming260=oldTiming;perfMode212=old;invalidate233();clutRoom231.closeRoom();scroll19.clear();c.rooms.clear();
}

// Exercise every wearable combination through the actual available ending path.
// Missing observed atlas data is reported, not substituted as original parity.
static void runOutfits281(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag281-ending-outfits.csv","w");if(!f)return;
    reportIo.print(f,"mask,observed_path,age,hash,shot,status,reference_age,cap_draws,shoe_draws,available_mask\n");
    Player summit{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    if(!dev255::supported(c.pack.world,43,345,260,summit,[](int x,int){return x>=327;})||!c.rooms.acquire(c.pack,0,pg,fg,loaded)||!pg){
        reportIo.print(f,"0,0,0,0,0,blocked_summit,0,0,0,%u\n",availableEndingWear291());reportIo.close(f);return;
    }
    scroll19.acquire(43);const auto oldCfg=gameSettings;gameSettings.disabledOutfits=0;
    Diagnostics hud{};Dust dust{};AnimationPlayer anim{};
    constexpr unsigned ages[]={271,631,1029,1519,1733,2032,2759};
    for(unsigned mask=0;mask<8&&!cancel253();++mask){
        session09::Stats st{};if(mask&1)st.inventory|=1;if(mask&2)st.awards|=dialogue20::shoes;if(mask&4)st.awards|=perf232::victoryFlag;
        const bool observed=observedEndingReady259()&&outfit251::observedEndingCompatible(st,0,availableEndingWear291());
        for(unsigned age:ages){
            if(cancel253())break;
            ending232.begin(observed);
            const unsigned actual=observed?age:std::min(age,ending232.summaryTick()/2);
            ending232.tick(actual);
            draw(summit,c.pack,pg,fg,anim,dust,nullptr,false,false,true,hud,fg!=nullptr,music,st,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
            const auto hash=frameHash212();
            char path[96];std::snprintf(path,sizeof(path),"jk-shot291-outfit-%u-%04u.rgb565",mask,age);
            const bool shot=capture233(path);
            const char* status=shot&&hash?(observed?"observed_candidate":"legacy_path_observed"):"capture_failed";
            reportIo.print(f,"%u,%u,%u,%08x,%u,%s,%u,%u,%u,%u\n",mask,unsigned(observed),ending232.age,unsigned(hash),unsigned(shot),status,
                age,endingWearDraws291[0],endingWearDraws291[1],availableEndingWear291());
            if(reportIo.flush(f)!=0)break;
            ending232={};
        }
    }
    ending232={};
    gameSettings=oldCfg;reportIo.close(f);invalidate233();scroll19.clear();c.rooms.clear();
}
#endif


#if JK_DEV_TOOLS
// Untimed visual replay of actual physics steps, with the production room
// selection and display offset left unchanged. Baseline / hybrid / baseline.
// Never changes physics, production rendering or personal save files.
static void runFallVisualAudit(RuntimeAssets& c,int campaign,
                          const std::array<unsigned char,64>& zones,CampaignMusic& music) {
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag-fall-visual.csv","w");
    if(!f)return;
    reportIo.print(f,"arm,trial,from_screen,frame,physics_screen,display_screen,x_q8,y_q8,vy_q8,mode,clut_ready,dma,hash,reference,shot,status\n");
    constexpr unsigned extra=36,count=10,frames=12;
    static std::array<Player,count> seeds{};
    static std::array<bool,count> found{};
    static uint32_t hashes[count][frames]{};
    found.fill(false);
    auto world=c.pack.world;
    world.controlProfile11=profile11;
    world.slopeFidelity022=slopeFidelity022;
    // Select physically valid airborne states at the seam, not teleports in
    // the measured replay. Try near-seam offsets before more distant states.
    for(unsigned s=0;s<count&&!cancel253();++s){
        const bool priority=s<extra;
        const int from=priority? (s<9?7:s<18?6:s<27?11:10) : 43-int(s-extra);
        const int room=43-from,boundary=(room+1)*roomHeight*unit-bodyHeight/2;
        const int band=priority?int(s%9)/3:0;
        const int velocity=priority?int(s%3)+1:3;
        const int right=roomWidth-width253(world)/unit;
        const int begin=priority?band*right/3:0;
        const int end=priority?(band+1)*right/3:right;
        for(int dy=1;dy<=24&&!found[s];++dy){
            for(int x=begin;x<=end&&!found[s];++x){
                Player p{};p.x=x*unit;p.y=boundary-dy*unit;
                p.vy=world.physics.terminal*velocity/3;p.grounded=false;
                if(roomOf(p)!=room||!validBody(world,p))continue;
                Player q=p;
                for(unsigned t=0;t<4;++t){
                    world.tick12=t;step(q,{},world);
                    if(roomOf(q)==room+1&&validBody(world,q)){
                        seeds[s]=p;found[s]=true;break;
                    }
                    if(roomOf(q)!=room||q.grounded||!validBody(world,q))break;
                }
            }
        }
    }
    const auto oldCfg=gameSettings;
    const auto oldMode=perfMode212;
    const bool oldDiag=diag222,oldDma=dmaUpload284;
    gameSettings.fps=false;gameSettings.battery=false;gameSettings.parallax=true;
    Diagnostics hud{};Dust dust{};
    bool cancelled=false;unsigned extraShots=0;
    constexpr unsigned modes[]={0u,511u,511u,0u};
    constexpr bool dma[]={false,true,true,false};
    constexpr bool prefetch[]={false,true,true,false};
    constexpr unsigned sync[]={0u,0u,0u,0u};
    constexpr unsigned arms=sizeof(modes)/sizeof(modes[0]);
    for(unsigned arm=0;arm<arms&&!cancelled;++arm){
        auditTextureSync=sync[arm];
        progress222("S06 FIX REGRESSION",arm*100/arms,arm,arms);
        music.stop();scroll19.clear();c.rooms.clear();invalidate233();clutRoom231.closeRoom();
        perfMode212=0;diag222=false;
        dmaUpload284=dma[arm]&&verifyDmaCopy284<4096>();
        if(prefetch[arm])clutRoom231.enablePrefetch();
        if(FILE* config=reportIo.open("jk-diag-s06-arms.csv",arm==0?"w":"a")){
            if(arm==0)reportIo.print(config,"arm,mode,dma_requested,dma_verified,prefetch_requested,clut_capacity,sync\n");
            reportIo.print(config,"%u,%u,%u,%u,%u,%u,%u\n",arm,modes[arm],unsigned(dma[arm]),unsigned(dmaUpload284),unsigned(prefetch[arm]),clutRoom231.capacity(),sync[arm]);
            reportIo.close(config);
        }
        render_policy::Hybrid policy;
        int lastZone=-1;
        for(unsigned s=0;s<count&&!cancelled;++s){
            const int from=s<extra?(s<9?7:s<18?6:s<27?11:10):43-int(s-extra);
            if(!found[s]){
                reportIo.print(f,"%u,%u,%d,0,0,0,0,0,0,0,0,%u,00000000,00000000,0,no_valid_seed\n",arm,s,from,unsigned(dmaUpload284));
                continue;
            }
            Player p=seeds[s];AnimationPlayer anim{};session09::Stats st{};
            for(unsigned frame=0;frame<frames;++frame){
                if(cancel253()){cancelled=true;break;}
                if(frame){
                    const auto old=p;world.tick12=frame-1;step(p,{},world);
                    anim.advance(p,c.pack,old.x,!old.grounded&&p.grounded,
                       old.vx&&p.vx&&((old.vx<0)!=(p.vx<0))&&!p.grounded);
                }
                anim.sceneTick=frame;st.ticks=frame;
                const int room=roomOf(p),screen=43-room;
                if(room<0||room>=world.roomCount||!validBody(world,p)){
                    reportIo.print(f,"%u,%u,%d,%u,%d,0,%d,%d,%d,0,0,%u,00000000,00000000,0,invalid_pose\n",arm,s,from,frame,screen,p.x,p.y,p.vy,unsigned(dmaUpload284));
                    break;
                }
                const auto shown=scenePose(p);
                const int displayed=43-shown.room;
                if(roomOf(shown.player)!=shown.room){
                    if(FILE* seam=reportIo.open("jk-diag-scene-owner.csv","a")){
                        reportIo.print(seam,"fall,%u,%u,%u,%d,%d,%d\n",arm,s,frame,screen,displayed,43-roomOf(shown.player));
                        reportIo.close(seam);
                    }
                }
                const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
                if(!c.rooms.acquire(c.pack,room,page,front,loaded)||!page){
                    reportIo.print(f,"%u,%u,%d,%u,%d,%d,%d,%d,%d,0,0,%u,00000000,00000000,0,load_failed\n",arm,s,from,frame,screen,displayed,p.x,p.y,p.vy,unsigned(dmaUpload284));
                    break;
                }
                if(lastZone!=zones[screen-1]){lastZone=zones[screen-1];music.start(campaign,lastZone);}
                scroll19.acquire(screen);
                bool changed=false;
                const unsigned selected=modes[arm]?policy.select(screen,controls11::originalSprites(c.pack)&&play254&&vram212.available(),true,false):0u;
                const unsigned wanted=screen==6&&selected?modes[arm]:selected;
                if(wanted!=perfMode212){
                    perfMode212=wanted;invalidate233();empty230={};cull232={};changed=true;
                }
                if((wanted&16u)&&parallax19::eligible(screen)&&(!scroll19.header()||!prepareClut233(screen,false))){
                    policy.reject();perfMode212=0;invalidate233();empty230={};cull232={};changed=true;
                }
                const int direction=render_policy::streamDirection(p.vy,p.y-room*roomHeight*unit,roomHeight*unit);
                scroll19.predict(screen,direction);
                if(prefetch[arm]&&(wanted&16u))clutRoom231.predict(screen,direction);
                c.rooms.predictDirection(c.pack,room,-direction,true);
                draw(shown,c.pack,page,front,anim,dust,nullptr,false,false,loaded||changed,hud,front!=nullptr,music,st,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
                const uint32_t hash=frameHash212();
                if(arm==0)hashes[s][frame]=hash;
                const uint32_t reference=hashes[s][frame];
                const bool mismatch=arm&&hash!=reference;
                const bool wrongRoom=screen!=displayed;
                bool shot=false;
                if((arm<2||s==4||arm>=arms-2)||(mismatch&&extraShots<96)){
                    char path[96];
                    std::snprintf(path,sizeof(path),"jk-shot-fall-A%u-S%02d-R%02u-F%02u.rgb565",arm,from,s,frame);
                    shot=capture233(path);
                    if(arm>=2&&s!=4&&arm<arms-2)++extraShots;
                }
                const char* status=!hash?"hash_failed":wrongRoom?"display_room_mismatch":modes[arm]&&(!selected||wanted!=perfMode212)?"hybrid_fallback":mismatch?"pixel_mismatch":"ok";
                reportIo.print(f,"%u,%u,%d,%u,%d,%d,%d,%d,%d,%u,%u,%u,%08x,%08x,%u,%s\n",arm,s,from,frame,screen,displayed,p.x,p.y,p.vy,perfMode212,unsigned(clutRoom231.ready),unsigned(dmaUpload284),unsigned(hash),unsigned(reference),unsigned(shot),status);
            }
        }
    }
    auditTextureSync=0;
    music.stop();invalidate233();clutRoom231.closeRoom();scroll19.clear();c.rooms.clear();
    perfMode212=oldMode;diag222=oldDiag;dmaUpload284=oldDma;gameSettings=oldCfg;
    reportIo.close(f);
    mark222("fall_visual_audit",cancelled?"cancelled":"returned_review_required");
}
#endif
