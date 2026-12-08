static void profileGE232(unsigned screen,unsigned arm){
    const auto* h=scroll19.header();const auto* pixels=scroll19.pixels();if(!h||!pixels)return;
    for(int key=-1;key<int(h->count)+4;++key){
        sceKernelCheckCallback();if(exitRequested||powerEvents13.load())break;
        SceCtrlData pad{};sceCtrlPeekBufferPositive(&pad,1);if(pad.Buttons&PSP_CTRL_CIRCLE)break;
        resetTex232();sceGuStart(GU_CALL,serialList232);
        sceGuEnable(GU_TEXTURE_2D);sceGuTexFilter(GU_NEAREST,GU_NEAREST);sceGuTexWrap(GU_CLAMP,GU_CLAMP);
        sceGuScissor(screenLeft,0,roomScreenWidth,screenHeight);sceGuEnable(GU_ALPHA_TEST);sceGuAlphaFunc(GU_GREATER,0,0xff);
        sceGuEnable(GU_BLEND);sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);
        if(key>=0&&key<4){const bool mid=key>=2, bottom=key%2;const int split=screenPixels(256*platformer::unit);
            const uint16_t* src=pixels+(mid?parallax19::pageBytes/2:0)+(bottom?512*256:0);
            if(!mid){sceGuDisable(GU_BLEND);sceGuDisable(GU_ALPHA_TEST);sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGB);sceGuScissor(0,0,480,272);}
            texture231(src,mid?GU_PSM_4444:GU_PSM_5650,512,bottom?128:256,key);
            sprite(0,0,platformer::roomWidth,bottom?platformer::roomHeight-256:256,screenLeft,bottom?split:0,screenLeft+roomScreenWidth,bottom?screenHeight:split);
        }else if(key>=4){serialKey232=key;drawScroll19(bool(h->layer[key-4].front),60);serialKey232=-1;}
        sceGuDisable(GU_BLEND);sceGuDisable(GU_ALPHA_TEST);sceGuDisable(GU_TEXTURE_2D);sceGuScissor(0,0,480,272);
        const int bytes=sceGuFinish();if(bytes<=0||unsigned(bytes)>sizeof(serialList232))break;
        // GU writes its lists through an uncached alias. No CPU writes to this list/vertices during execution.
        // Each wrapper is submitted only after the previous list has completed, and no vblank is included.
        uint32_t sample[7]{};bool valid=true;
        for(unsigned k=0;k<8;++k){const auto t=sceKernelGetSystemTimeWide();sceGuStart(GU_DIRECT,list);sceGuCallList(serialList232);sceGuFinish();sceGuSync(GU_SYNC_FINISH,GU_SYNC_WHAT_DONE);if(k)sample[k-1]=uint32_t(sceKernelGetSystemTimeWide()-t);if(exitRequested||powerEvents13.load()){valid=false;break;}}
        if(!valid)break;
        std::sort(sample,sample+7);
        int f=open("jk-diag250-ge-serial.csv",O_WRONLY|O_CREAT|O_APPEND,0666);if(f>=0){if(lseek(f,0,SEEK_END)==0)Hardware16::writeFormat(f,"screen,arm,mode,key,tick,samples,min_us,median_us,p95_us,list_bytes\n");Hardware16::writeFormat(f,"%u,%u,%u,%d,60,7,%u,%u,%u,%u\n",screen,arm,perfMode212,key,unsigned(sample[0]),unsigned(sample[3]),unsigned(sample[6]),unsigned(bytes));close(f);}
    }
    resetTex232();
}

static void runPerf212(RuntimeAssets& content,int campaign,const CampaignMusic& music,bool hasForeground,const session09::Stats& realStats,bool hotRooms=false){
    constexpr unsigned hotModes[]{0u,63u,191u,319u,447u};
    int fd=-1;char name[80];
    const char* pattern=hotRooms?"jk-auto285-hot-%03u.csv":release281?"jk-auto281-hybrid-%03u.csv":physical280?"jk-auto280-physical-%03u.csv":repair263?"jk-auto264-repair-%03u.csv":hardware264?"jk-auto264-hardware-%03u.csv":"jk-auto250-%03u.csv";
    for(unsigned i=0;i<1000;++i){
        std::snprintf(name,sizeof(name),pattern,i);
        // Some PSP filesystem implementations map existing-file errors differently.
        if(access(name,F_OK)==0)continue;
        fd=open(name,O_WRONLY|O_CREAT|O_EXCL,0666);
        if(fd>=0)break;
        const int initialErr=errno;
        if(access(name,F_OK)==0)continue;
        // Isolated benchmark folder, single writer; some PSP FAT drivers
        // reject O_EXCL. Never truncate an existing report.
        fd=open(name,O_WRONLY|O_CREAT,0666);
        if(fd>=0){mark222("render_csv","create_without_excl");break;}
        const int fallbackErr=errno;
        char detail[80];std::snprintf(detail,sizeof(detail),"exclusive_errno_%d_fallback_errno_%d",initialErr,fallbackErr);
        mark222("render_csv",detail);break;
    }
    if(fd<0){perfBenchStatus212=-1;mark222("render_csv","open_failed");return;}
    const unsigned oldMode=perfMode212;const unsigned armCount=hotRooms?unsigned(sizeof(hotModes)/sizeof(*hotModes)):focus253?(release281?2u:physical280?3u:hardware264?3u:candidate263||repair263?4u:matrix262?unsigned(sizeof(modes262)/sizeof(*modes262)):compare259?2u:1u):diag222?unsigned(sizeof(perf233::modes)/sizeof(perf233::modes[0])):4u;const unsigned total=(hotRooms?4u:repair263?2u:focus253&&!compareAll261?7u:unsigned(content.pack.world.roomCount))*armCount;
    const unsigned timedFrames=(hotRooms||release281||physical280)?perf212::warmup+perf212::samples:matrix262||repair263?72u:compareAll261?36u:perf212::warmup+perf212::samples;
    const unsigned warmupFrames=compareAll261?12u:perf212::warmup;
    unsigned done=0;bool ok=true,stopped=false;perfBench212=true;perfBenchStatus212=0;if(diag222)clutRoom231.init();perfStart221=sceKernelGetSystemTimeWide();
    Diagnostics noHud{};Dust noDust{};auto stats=realStats;auto world=content.pack.world;world.controlProfile11=profile11;if(focus253){world.parity253=true;world.slopeFidelity022=true;world.terrain12=&referenceTerrain253;}
    auto write=[&](const char* text){ok=Hardware16::writeFormat(fd,"%s",text)&&ok;};
    write("version,campaign,screen,room,mode,status,frames,missed_vblanks,frame_total_us,frame_p95_us,frame_p99_us,frame_max_us,ge_p95_us,ge_p99_us,cpu_p95_us,load_us,uploads,upload_us,resets,hash,baseline_hash,hash_match,free_kib,largest_kib,cpu_mhz,battery_pct,temperature_c,parallax_available,vram_available,gu_max_bytes\n");
    // Release the activation chord before accepting Circle cancellation.
    auto cancel=[&](){sceKernelCheckCallback();SceCtrlData p{};sceCtrlPeekBufferPositive(&p,1);return exitRequested||powerEvents13.load()!=0||bool(p.Buttons&PSP_CTRL_CIRCLE);};
    for(int room=world.roomCount-1;room>=0&&!stopped&&ok;--room){
        if(hotRooms){const int screen=world.roomCount-room;if(screen!=4&&screen!=5&&screen!=14&&screen!=42)continue;}
        else if(repair263){const int screen=world.roomCount-room;if(screen!=15&&screen!=17)continue;}
        else if(focus253&&!compareAll261&&!((matrix262||hardware264)?stressScreen262(world.roomCount-room):selected253(world.roomCount-room)))continue;
        platformer::Player seed;const bool supported=perf212::spawn(world,room,seed);uint32_t baselineHash=0;
        uint32_t baselineReplay=0;std::array<uint32_t,3> baselineDynamic{};
        for(unsigned arm=0;arm<armCount;++arm){const unsigned mode=hotRooms?hotModes[arm]:focus253?(release281?(arm==0?0u:render_policy::modeForScreen(world.roomCount-room)):physical280?physicalModes280[arm]:hardware264?hardwareModes264[arm]:candidate263?candidates263[arm]:repair263?repairs263[arm]:matrix262?modes262[arm]:compare259&&arm==0?0u:perf233::candidate):diag222?perf233::modes[arm]:perf212::modes[arm];
            if(cancel()){stopped=true;break;}
            perfPercent212=perf212::percent(done,total);perfScreen212=unsigned(world.roomCount-room);perfMode212=mode;invalidate233();perfUploads212=perfUploadUs212=0;clutBinds231=0;layerProfile231={};alphaSkips232=occlusionSkips232=clippedPixels232=stateHits232=residentBytes232=0;for(auto& ptr:resident232)ptr=nullptr;cull232.room=-1;
            if(diag222){char label[48];std::snprintf(label,sizeof(label),"render_S%u_M%u",perfScreen212,mode);mark222(label,"begin");}
            perf212::Window w;uint32_t hash=0,loadUs=0,maxBytes=0;bool parallax=false;
            perf230::Samples phases{};uint32_t replay=2166136261u;std::array<uint32_t,3> dynamic{};unsigned skipCount=0;uint32_t skippedBefore=skipped230;bool replayComplete=false;
            const char* status="ok";const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
            if(!supported)status="no_spawn";
            else if((mode&4)&&!vram212.available())status="no_vram";
            else {
                const auto t=sceKernelGetSystemTimeWide();
                if(!content.rooms.acquire(content.pack,room,page,front,loaded))status="room_load_failed";
                else if(campaign==4&&world.roomCount==43){scroll19.acquire(43-room);parallax=scroll19.header()!=nullptr;}
                else scroll19.acquire(-1);
                if((mode&16)&&campaign==4&&world.roomCount==43&&parallax19::eligible(43-room)&&(!parallax||!prepareClut233(43-room,true)))status="clut_unavailable";
                loadUs=uint32_t(sceKernelGetSystemTimeWide()-t);
            }
            if(std::strcmp(status,"ok")==0){
                // One identical static frame, hash only the gameplay area (not the progress indicator).
                AnimationPlayer staticAnim{};
                draw(scenePose(seed),content.pack,page,front,staticAnim,noDust,nullptr,false,false,true,noHud,hasForeground,music,stats,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();hash=frameHash212();
                if(arm==0)baselineHash=hash;
                if(diag222&&!release281&&!physical280&&!repair263&&!hardware264&&(!compareAll261||selected253(perfScreen212))&&(mode==perf233::candidate||(compare259&&arm==0))){char shot[96];std::snprintf(shot,sizeof(shot),compare259&&arm==0?"jk-shot259-base-%02u-static.rgb565":"jk-shot250-level-%02u-static.rgb565",perfScreen212);const bool wrote=capture233(shot);mark222(shot,wrote?"captured":"capture_failed");}
                platformer::Player p=seed;AnimationPlayer anim{};
                auto prevTime=sceKernelGetSystemTimeWide();auto prevV=sceDisplayGetVcount();
                for(unsigned i=0;i<timedFrames;++i){
                    if(cancel()){status="cancelled";stopped=true;break;}
                    perfPercent212=perf212::percent(done*timedFrames+i,total*timedFrames);
                    const auto physicsStart=sceKernelGetSystemTimeWide();
                    auto old=p;world.tick12=i;auto in=perf212::input(i);platformer::step(p,in,world);
                    if(scenePose(p).room!=room||!platformer::validBody(world,p)){p=seed;anim={};++w.resets;}
                    const auto physicsEnd=sceKernelGetSystemTimeWide();
                    anim.advance(p,content.pack,old.x,!old.grounded&&p.grounded,old.vx&&p.vx&&((old.vx<0)!=(p.vx<0))&&!p.grounded);
                    anim.sceneTick=i+1;
                    const auto animEnd=sceKernelGetSystemTimeWide();
                    auto d=draw(scenePose(p),content.pack,page,front,anim,noDust,nullptr,false,false,false,noHud,hasForeground,music,stats,false,false);
                    sceDisplayWaitVblankStart();sceGuSwapBuffers();
                    const auto now=sceKernelGetSystemTimeWide();const auto vb=sceDisplayGetVcount();
                    if(i>=warmupFrames){phases.add(uint32_t(physicsEnd-physicsStart),uint32_t(animEnd-physicsEnd),prep230,scene230,uint32_t(now-d.geEnd));w.add(uint32_t(now-prevTime),d.ge,d.cpu,vb-prevV);maxBytes=std::max<uint32_t>(maxBytes,static_cast<uint32_t>(d.commandBytes));}
                    prevTime=now;prevV=vb;
                }
                skipCount=skipped230-skippedBefore;
                // Untimed replay: exact Q8 state and selected frame hashes at fixed ticks.
                // Separate from the timing window: framebuffer reads cannot pollute the measured GE time.
                if(!stopped){p=seed;anim={};
                    for(unsigned i=0;i<perf212::warmup+perf212::samples;++i){
                        if(cancel()){stopped=true;status="cancelled";break;}
                        auto old=p;world.tick12=i;auto in=perf212::input(i);platformer::step(p,in,world);
                        if(scenePose(p).room!=room||!platformer::validBody(world,p)){p=seed;anim={};}
                        anim.advance(p,content.pack,old.x,!old.grounded&&p.grounded,old.vx&&p.vx&&((old.vx<0)!=(p.vx<0))&&!p.grounded);anim.sceneTick=i+1;
                        replay=perf230::mixPlayer(replay,p);replay=perf230::mix(replay,unsigned(anim.state));replay=perf230::mix(replay,anim.frame);
                        if(i==11||i==59||i==131){unsigned k=i==11?0:i==59?1:2;
                            layerProfile231.active=diag222;
                            draw(scenePose(p),content.pack,page,front,anim,noDust,nullptr,false,false,false,noHud,hasForeground,music,stats,false,false);
                            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();dynamic[k]=frameHash212();layerProfile231.active=false;
                            if(diag222&&!release281&&!physical280&&!repair263&&!hardware264&&(!compareAll261||selected253(perfScreen212))&&(mode==perf233::candidate||(compare259&&arm==0))&&k==1){char shot[96];std::snprintf(shot,sizeof(shot),compare259&&arm==0?"jk-shot259-base-%02u-motion.rgb565":"jk-shot250-level-%02u-motion.rgb565",perfScreen212);const bool wrote=capture233(shot);mark222(shot,wrote?"captured":"capture_failed");}}
                    }
                    replayComplete=!stopped;
                    if(arm==0&&replayComplete){baselineReplay=replay;baselineDynamic=dynamic;}
                }
                if(!stopped&&(mode&16)&&parallax&&!clutBinds231)status="clut_no_binds";
                if(!stopped&&(mode&perf232::residency)&&parallax&&(!residencyReadback233||!residentBytes232))status="vram_unavailable_or_readback_failed";
                if(!stopped&&hash&&baselineHash&&hash!=baselineHash)status="pixel_mismatch";
                else if(!stopped&&(!hash||!baselineHash))status="hash_unavailable";
                if(!stopped&&(!replayComplete||!baselineReplay||!baselineDynamic[0]||!baselineDynamic[1]||!baselineDynamic[2]||!dynamic[0]||!dynamic[1]||!dynamic[2]))status="replay_unavailable";
                else if(!stopped&&replay!=baselineReplay)status="physics_mismatch";
                else if(!stopped&&dynamic!=baselineDynamic)status="dynamic_pixel_mismatch";
            }
            ok=Hardware16::writeFormat(fd,"%s,%d,%d,%d,%u,%s,%u,%u,%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%08x,%08x,%d,%u,%u,%d,%d,%d,%d,%d,%u\n",
                JUMPKINGLET_VERSION,campaign,world.roomCount-room,room,mode,status,unsigned(w.count),unsigned(w.missed),static_cast<unsigned long long>(w.total),unsigned(w.p95()),unsigned(w.p99()),unsigned(w.peak),
                unsigned(perf212::Window::quantile(w.ge,w.count,95)),unsigned(perf212::Window::quantile(w.ge,w.count,99)),unsigned(perf212::Window::quantile(w.cpu,w.count,95)),unsigned(loadUs),unsigned(perfUploads212),unsigned(perfUploadUs212),unsigned(w.resets),unsigned(hash),focus253&&!compare259?0u:unsigned(baselineHash),(!focus253||compare259)&&hash&&baselineHash?int(hash==baselineHash):-1,unsigned(sceKernelTotalFreeMemSize()/1024),unsigned(sceKernelMaxFreeMemSize()/1024),int(scePowerGetCpuClockFrequencyInt()),int(scePowerGetBatteryLifePercent()),int(scePowerGetBatteryTemp()),int(parallax),int(vram212.available()),unsigned(maxBytes))&&ok;
            if(diag222){int cf=open("jk-diag250-culling.csv",O_WRONLY|O_CREAT|O_APPEND,0666);if(cf>=0){if(lseek(cf,0,SEEK_END)==0)Hardware16::writeFormat(cf,"screen,arm,mode,alpha_skips,occlusion_skips,clipped_pixels,state_hits,resident_bytes\n");Hardware16::writeFormat(cf,"%u,%u,%u,%u,%u,%u,%u,%u\n",perfScreen212,arm,mode,alphaSkips232,occlusionSkips232,clippedPixels232,stateHits232,residentBytes232);close(cf);}}
            if(diag222){char label[48];std::snprintf(label,sizeof(label),"render_S%u_M%u",perfScreen212,mode);mark222(label,status);
                // Close each row so a hard crash cannot discard all profiling results.
                char phaseName[96];std::snprintf(phaseName,sizeof(phaseName),"jk-perf250-%s",name);
                int f=open(phaseName,O_WRONLY|O_CREAT|O_APPEND,0666);
                if(f>=0){if(lseek(f,0,SEEK_END)==0)Hardware16::writeFormat(f,"screen,arm,mode,status,samples,physics_p95_us,physics_p99_us,animation_p95_us,animation_p99_us,prepare_p95_us,prepare_p99_us,scene_submit_p95_us,scene_submit_p99_us,post_ge_p95_us,post_ge_p99_us,skipped_halves,replay_hash,baseline_replay,frame11,frame59,frame131,base11,base59,base131,cpu_mhz,free_kib,largest_kib\n");
                    Hardware16::writeFormat(f,"%u,%u,%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%d,%u,%u\n",perfScreen212,arm,mode,status,phases.count,
                        unsigned(phases.q(0,95)),unsigned(phases.q(0,99)),unsigned(phases.q(1,95)),unsigned(phases.q(1,99)),unsigned(phases.q(2,95)),unsigned(phases.q(2,99)),unsigned(phases.q(3,95)),unsigned(phases.q(3,99)),unsigned(phases.q(4,95)),unsigned(phases.q(4,99)),skipCount,
                        unsigned(replayComplete?replay:0),unsigned(baselineReplay),unsigned(dynamic[0]),unsigned(dynamic[1]),unsigned(dynamic[2]),unsigned(baselineDynamic[0]),unsigned(baselineDynamic[1]),unsigned(baselineDynamic[2]),int(scePowerGetCpuClockFrequencyInt()),unsigned(sceKernelTotalFreeMemSize()/1024),unsigned(sceKernelMaxFreeMemSize()/1024));close(f);}}

            if(diag222){char lname[96];std::snprintf(lname,sizeof(lname),"jk-layers250-%s",name);
                int lf=open(lname,O_WRONLY|O_CREAT|O_APPEND,0666);
                if(lf>=0){if(lseek(lf,0,SEEK_END)==0)Hardware16::writeFormat(lf,"screen,arm,mode,key,binds,draws,cpu_submit_total_us,clut_binds_all_frames,clut_ready\n");
                    for(unsigned k=0;k<12;++k)Hardware16::writeFormat(lf,"%u,%u,%u,%u,%u,%u,%u,%u,%u\n",perfScreen212,arm,mode,k,layerProfile231.binds[k],layerProfile231.draws[k],layerProfile231.cpu[k],clutBinds231,unsigned(clutRoom231.ready));
                     close(lf);}}
            if(diag222&&!focus253&&!stopped&&parallax&&(arm==0||mode==perf233::candidate)&&std::strcmp(status,"ok")==0){mark222("serial_ge","begin");profileGE232(perfScreen212,arm);mark222("serial_ge","returned");}
            if(stopped)break;
            ++done;
        }
    }
    if(close(fd)!=0)ok=false;
    perfBench212=false;perfMode212=oldMode;invalidate233();clutRoom231.closeRoom();
    scroll19.clear();content.rooms.clear(); // do not leave live run pointing to a test room
    perfBenchStatus212=!ok?-1:stopped?2:1;
}


// A/B/A transition replay: forward, backward and repeated worst-room hops. Each
// traversal uses the same room order and fixed animation ticks. Warm cache hits,
// predictive worker loads, re-entry and slot reuse are exercised outside timing.
static void transitions233(RuntimeAssets& content,const CampaignMusic& music,bool foreground,const session09::Stats& stats,unsigned candidateMode=perf233::candidate,bool hybrid=false){
    using namespace platformer;
    const unsigned old=perfMode212;auto world=content.pack.world;
    Diagnostics hud{};Dust dust{};constexpr unsigned steps=perf233::visits;
    uint32_t reference[steps][3]{};unsigned captures=0;
    bool cancelled=false;clutRoom231.init();
    for(unsigned arm=0;arm<3&&!cancelled;++arm){
        perfMode212=arm==1?candidateMode:0;invalidate233();scroll19.clear();content.rooms.clear();
        for(unsigned i=0;i<steps&&!cancelled;++i){
            sceKernelCheckCallback();SceCtrlData pad{};sceCtrlPeekBufferPositive(&pad,1);
            if(exitRequested||powerEvents13.load()||(pad.Buttons&PSP_CTRL_CIRCLE)){cancelled=true;break;}
            const int screen=perf233::screen(i),room=43-screen;
            if(hybrid&&arm==1){const unsigned mode=render_policy::modeForScreen(screen);
                if(mode!=perfMode212){perfMode212=mode;invalidate233();clutRoom231.closeRoom();}}
            Player p{};const uint16_t *page=nullptr,*front=nullptr;bool changed=false;
            bool ok=perf212::spawn(world,room,p)&&content.rooms.acquire(content.pack,room,page,front,changed);
            bool ready=false;uint32_t hashes[3]{};
            if(ok){
                scroll19.acquire(screen);ready=(perfMode212&16u)&&prepareClut233(screen,false);
                const int next=i+1<steps?perf233::screen(i+1):screen;
                scroll19.predict(screen,next>=screen?1:-1);
                content.rooms.predict(content.pack,room,next>=screen?-1:1,p.y-room*roomHeight*unit);
                for(unsigned k=0;k<3;++k){
                    AnimationPlayer anim{};anim.sceneTick=perf233::ticks[k];
                    draw(p,content.pack,page,front,anim,dust,nullptr,false,false,changed&&k==0,hud,foreground,music,stats,false,false);
                    sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();hashes[k]=frameHash212();
                    if(arm==0)reference[i][k]=hashes[k];
                    else if(arm==1&&hashes[k]&&reference[i][k]&&hashes[k]!=reference[i][k]&&captures<6){
                        char path[80];std::snprintf(path,sizeof(path),"jk-shot250-transition-%03u-%u.rgb565",i,k);if(capture233(path))++captures;
                    }
                }
            }
            const bool matched=ok&&hashes[0]&&hashes[1]&&hashes[2]&&hashes[0]==reference[i][0]&&hashes[1]==reference[i][1]&&hashes[2]==reference[i][2];
            const bool expected=arm==1&&(perfMode212&16u)&&parallax19::eligible(screen);
            const char* status=!ok?"load_failed":expected&&!ready?"clut_unavailable":expected&&(perfMode212&perf232::residency)&&(!residencyReadback233||!residentBytes232)?"vram_unavailable_or_readback_failed":!matched?"pixel_mismatch":"ok";
            int fd=open("jk-diag250-transitions.csv",O_WRONLY|O_CREAT|O_APPEND,0666);
            if(fd>=0){if(lseek(fd,0,SEEK_END)==0)Hardware16::writeFormat(fd,"arm,visit,screen,mode,status,clut_ready,resident_bytes,hash0,hash1,hash2,ref0,ref1,ref2\n");
                Hardware16::writeFormat(fd,"%u,%u,%d,%u,%s,%u,%u,%08x,%08x,%08x,%08x,%08x,%08x\n",arm,i,screen,perfMode212,status,unsigned(ready),residentBytes232,unsigned(hashes[0]),unsigned(hashes[1]),unsigned(hashes[2]),unsigned(reference[i][0]),unsigned(reference[i][1]),unsigned(reference[i][2]));close(fd);}
            if(i%8==0){progress222("ROOM TRANSITIONS",80+unsigned((arm*steps+i)*8/(3*steps)),arm*steps+i,3*steps);}
        }
    }
    invalidate233();clutRoom231.closeRoom();scroll19.clear();content.rooms.clear();perfMode212=old;
}

