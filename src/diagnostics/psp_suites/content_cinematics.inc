#if JK_DEV_TOOLS
// Focused native visual diagnostic: known summit page only, not the complete ending.
// Unobserved scene areas remain black; no substitute assets, saved state or timing changes.
static void runCameraPreview257(RuntimeAssets& c,bool actors=false,bool continuous=false,bool splitSky=false){
    using namespace assets;
    using namespace platformer;
    FILE* f=reportIo.open(continuous?"jk-diag258-cinematic-sequence.csv":splitSky?"jk-diag258-sky-preview.csv":actors?"jk-diag257-actor-preview.csv":"jk-diag257-camera-preview.csv","w");
    if(!f)return;
    if(continuous)reportIo.print(f,"sequence,frames,expected_frames,draws,expected_draws,elapsed_us,vblanks,missed_vblanks,cpu_sum_us,ge_wait_sum_us,cpu_max_us,ge_wait_max_us,frame_max_us,gu_max_bytes,free_before_bytes,free_after_bytes,sky_experiment,cpu_mhz,status\n");
    else reportIo.print(f,"tick,camera_x_q8,camera_y_q8,known_area_floor_px2,foreground,hash,captured,actor_draws,status\n");
    const auto blocked=[&](const char* reason){
        if(continuous)reportIo.print(f,"sequence,0,%u,0,%u,0,0,0,0,0,0,0,0,0,0,0,0,%d,%s\n",cinematic257::preview::frameCount,cinematic257::preview::drawCount,int(scePowerGetCpuClockFrequencyInt()),reason);
        else reportIo.print(f,"0,0,0,0,0,0,0,0,%s\n",reason);
    };
    const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
    if(!c.rooms.acquire(c.pack,0,page,front,loaded)||!page){
        blocked("blocked_missing_summit");reportIo.close(f);return;
    }
    SceUID actorBlock=-1;
    const cinematic257::preview::Data* actorData=nullptr;
    if(actors){
        actorData=loadSidecar20("data/ending257-preview.bin",actorBlock,cinematic257::preview::valid);
        if(!actorData){blocked("blocked_missing_or_invalid_actor_data");reportIo.close(f);return;}
    }
    SceUID skyBlock=-1;
    const cinematic257::sky::Data* skyData=nullptr;
    if(splitSky&&sceKernelTotalFreeMemSize()>int(sizeof(cinematic257::sky::Data)+512*1024))
        skyData=loadSidecar20("data/ending258-sky.bin",skyBlock,cinematic257::sky::valid);
    if(splitSky&&!skyData&&!continuous){
        blocked("blocked_sky_missing_or_memory");
        if(actorBlock>=0)sceKernelFreePartitionMemory(actorBlock);
        reportIo.close(f);
        return;
    }
    // Timing window contains no screenshot reads or file writes.
    uint64_t totalCPU=0,totalGE=0,totalFrame=0;unsigned maxCPU=0,maxGE=0,maxFrame=0,maxList=0;
    unsigned count=0,missed=0,totalDraws=0,vblankTotal=0;
    const unsigned freeBefore=unsigned(sceKernelTotalFreeMemSize());
    constexpr unsigned cameraTicks[]={3,120,274,1386,1400,1522,2035};
    constexpr unsigned actorTicks[]={3,274,634,827,1032,1522,1523,1736,2035,5340};
    const auto* ticks=actors?actorTicks:cameraTicks;
    const unsigned iterations=continuous?cinematic257::preview::frameCount:unsigned(actors?sizeof(actorTicks)/sizeof(*actorTicks):sizeof(cameraTicks)/sizeof(*cameraTicks));
    if(continuous)sceDisplayWaitVblankStart();
    auto prevTime=sceKernelGetSystemTimeWide();auto prevV=sceDisplayGetVcount();
    for(unsigned j=0;j<iterations;++j){
        const auto t=continuous?cinematic257::preview::firstTick+j:ticks[j];
        if(cancel253())break;
        const auto offset=cinematic257::cameraAt(t);
        const auto visible=cinematic257::clipScene({0,0,roomWidth*unit,roomHeight*unit},offset.x,offset.y);
        const unsigned area=visible.visible?unsigned(visible.dst.w/unit)*unsigned(visible.dst.h/unit):0;
        const auto started=sceKernelGetSystemTimeWide();
        resetTex232();
        sceGuStart(GU_DIRECT,list);
        sceGuDisable(GU_ALPHA_TEST);sceGuDisable(GU_BLEND);
        sceGuScissor(0,0,480,screenHeight);
        sceGuClearColor(0xff000000);sceGuClear(GU_COLOR_BUFFER_BIT);
        const unsigned actorDraws=drawObservedScene259(page,front,actorData,skyData,t);
        const auto listBytes=sceGuFinish();const auto submitted=sceKernelGetSystemTimeWide();
        sceGuSync(GU_SYNC_FINISH,GU_SYNC_WHAT_DONE);const auto geDone=sceKernelGetSystemTimeWide();
        sceDisplayWaitVblankStart();sceGuSwapBuffers();
        if(continuous){
            const auto now=sceKernelGetSystemTimeWide();const auto vb=sceDisplayGetVcount();
            const unsigned cpu=unsigned(submitted-started),ge=unsigned(geDone-submitted),frame=unsigned(now-prevTime),delta=unsigned(vb-prevV);
            ++count;totalDraws+=actorDraws;totalCPU+=cpu;totalGE+=ge;totalFrame+=frame;vblankTotal+=delta;
            if(delta>1)missed+=delta-1;
            maxCPU=std::max(maxCPU,cpu);maxGE=std::max(maxGE,ge);maxFrame=std::max(maxFrame,frame);maxList=std::max(maxList,unsigned(listBytes));
            prevTime=now;prevV=vb;continue;
        }
        sceDisplayWaitVblankStart();
        char name[96];std::snprintf(name,sizeof(name),splitSky?"jk-shot258-sky-%04u.rgb565":actors?"jk-shot257-actor-%04u.rgb565":"jk-shot257-camera-%04u.rgb565",t);
        const bool captured=capture233(name);const auto hash=frameHash212();
        reportIo.print(f,"%u,%d,%d,%u,%u,%08x,%u,%u,%s\n",t,int(offset.x),int(offset.y),area,unsigned(front!=nullptr),unsigned(hash),unsigned(captured),actorDraws,captured&&hash?(skyData?"observed_experimental_sky":actors?"observed_actor_and_known_page_only":"observed_known_page_only"):"capture_failed");
        reportIo.flush(f);
    }
    if(continuous){
        const unsigned freeAfter=unsigned(sceKernelTotalFreeMemSize());
        reportIo.print(f,"sequence,%u,%u,%u,%u,%llu,%u,%u,%llu,%llu,%u,%u,%u,%u,%u,%u,%u,%d,%s\n",count,cinematic257::preview::frameCount,totalDraws,cinematic257::preview::drawCount,
            static_cast<unsigned long long>(totalFrame),vblankTotal,missed,static_cast<unsigned long long>(totalCPU),static_cast<unsigned long long>(totalGE),
            maxCPU,maxGE,maxFrame,maxList,freeBefore,freeAfter,unsigned(skyData!=nullptr),int(scePowerGetCpuClockFrequencyInt()),
            count==cinematic257::preview::frameCount&&totalDraws==cinematic257::preview::drawCount?"observed_full_sequence":"incomplete");
    }
    if(skyBlock>=0)sceKernelFreePartitionMemory(skyBlock);
    if(actorBlock>=0)sceKernelFreePartitionMemory(actorBlock);
    reportIo.close(f);
}
#endif

#if JK_DEV_TOOLS
static void runContent258(){
    FILE* f=reportIo.open("jk-diag258-content.csv","w");if(!f)return;
    reportIo.print(f,"case,status,detail\n");
    const auto row=[&](const char* n,bool ok,const char* detail){reportIo.print(f,"%s,%s,%s\n",n,ok?"synthetic_pass":"fail",detail);};
    if(npcData20){
        const auto& data=*npcData20;uint32_t flags=0;bool ordered=true;
        for(unsigned i=0;i<dialogue20::ravenCount;++i){
            const auto& p=data.perches[i];
            const auto before=flags;
            ordered&=!dialogue20::tickRaven(data,0,int(p.x)-1,int(p.y)-1,18,26,flags)&&flags==before;
            ordered&=dialogue20::tickRaven(data,p.screen,int(p.x)-1,int(p.y)-1,18,26,flags);
            ordered&=((flags&dialogue20::ravenMask)>>26)==i+1;
        }
        row("raven_order",ordered,"14 recorded perch contacts and wrong screen rejected");
        const auto& last=data.perches[dialogue20::ravenCount-1];
        const auto rect=dialogue20::ringRect(last);
        const bool ring=dialogue20::tickRing(data,last.screen,rect.x,rect.y,18,26,flags)&&(flags&dialogue20::goldRing);
        const auto after=flags;
        row("ring_once",ring&&!dialogue20::tickRing(data,last.screen,rect.x,rect.y,18,26,flags)&&flags==after,"synthetic final item pickup");
        // Use the actual imported merchant text/quote rules and advance every page.
        const auto& merchant=data.npcs[3];
        auto visit=[&](uint32_t& state){
            dialogue20::Conversation c{};
            for(unsigned t=0;t<=unsigned(merchant.delay)&&c.active<0;++t)
                c.tick(data,merchant.screen,merchant.triggerX,merchant.triggerY,18,26,state,t+1);
            if(c.active!=3||c.quote<0)return -1;
            const int kind=data.quotes[c.quote].kind;
            for(unsigned n=0;n<2*dialogue20::maxLines+2&&c.active>=0;++n)c.advance(data,0,state);
            return c.active<0?kind:-1;
        };
        uint32_t trade=(43u<<16)|(1u<<11); // prior intro heard; synthetic state
        const int offer=visit(trade);
        row("merchant_offer",offer==dialogue20::Sale&&(trade&dialogue20::heardSale),"sale dialogue completes");
        const int noGold=visit(trade);
        row("merchant_no_gold",noGold==dialogue20::NoGold&&!(trade&dialogue20::shoes),"no item without ring");
        trade|=dialogue20::goldRing;
        const int sale=visit(trade);
        row("merchant_exchange",sale==dialogue20::Sell&&(trade&dialogue20::shoes)&&!(trade&dialogue20::goldRing),"ring consumed shoes received after final page");
        const auto sold=trade;const int again=visit(trade);
        row("merchant_repeat",again==dialogue20::Sold&&(trade&dialogue20::shoes)&&!(trade&dialogue20::goldRing)&&trade==sold,"repeat sale does not recreate ring");
    }else reportIo.print(f,"npc_raven_merchant,blocked,missing dialogue sidecar\n");
    session09::Stats st{};unsigned disabled=0;
    row("unowned_toggle",!outfit251::toggle(st,disabled,outfit251::Cap)&&!disabled,"ownership required");
    st.inventory=1;st.awards=dialogue20::shoes|perf232::victoryFlag;
    bool gear=true;
    for(unsigned i:{unsigned(outfit251::Cap),unsigned(outfit251::Shoes),unsigned(outfit251::Crown)}){
        gear&=outfit251::enabled(st,disabled,i)&&outfit251::toggle(st,disabled,i)&&!outfit251::enabled(st,disabled,i)&&outfit251::owned(st,i);
        gear&=outfit251::toggle(st,disabled,i)&&outfit251::enabled(st,disabled,i);
    }
    row("equipment_roundtrip",gear&&!disabled,"cap shoes crown independent; ownership unchanged");
    reportIo.close(f);
}
#endif


#if JK_DEV_TOOLS
// Isolated real save I/O: verify item states at successive checkpoints, then
// ensure a separate profile cannot read them. Never use the live campaign key.
static void runInventoryPersistence259(RuntimeAssets& c){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag259-inventory-save.csv","w");if(!f)return;
    reportIo.print(f,"case,status,detail\n");
    auto row=[&](const char* n,bool ok,const char* detail){reportIo.print(f,"%s,%s,%s\n",n,ok?"pass":"fail",detail);};
    const auto& w=c.pack.world;Player seed{};
    if(!dev255::supported(w,1,240,260,seed)){
        reportIo.print(f,"inventory_save,blocked,no safe support\n");reportIo.close(f);return;
    }
    const int id=25900000+int(sceKernelGetSystemTimeWide()%1000000);
    session10::Store store;Player p=seed;session09::Stats st{};
    if(store.load(id,w,seed,p,st,2)||store.blocked){
        reportIo.print(f,"inventory_save,blocked,synthetic profile already exists or damaged\n");reportIo.close(f);return;
    }
    st.inventory=1;st.awards=dialogue20::goldRing|dialogue20::ravenMask; // stage corrected below
    st.awards=(st.awards&~dialogue20::ravenMask)|(dialogue20::ravenCount<<26);
    st.ticks=120;st.jumps=7;st.falls=2;st.best=42;
    auto verify=[&](const char* name){
        session10::Store restored;Player q=seed;session09::Stats got{};
        const bool saved=store.save(w,seed,st);
        const bool loaded=saved&&restored.load(id,w,seed,q,got,2);
        const bool equal=loaded&&got.inventory==st.inventory&&got.awards==st.awards&&got.ticks==st.ticks&&got.jumps==st.jumps&&got.falls==st.falls&&got.best==st.best&&q.x==seed.x&&q.y==seed.y;
        row(name,equal,"actual alternating Memory Stick records and reload");
        return equal;
    };
    const bool ring=verify("cap_ring_raven_roundtrip");
    st.awards=(st.awards&~dialogue20::goldRing)|dialogue20::shoes|dialogue20::heardSale;
    const bool trade=ring&&verify("exchange_persisted");
    if(trade){content240::complete(st);verify("victory_equipment_persisted");}
    else reportIo.print(f,"victory_equipment_persisted,blocked,previous roundtrip failed\n");
    session10::Store separate;session09::Stats empty{};p=seed;
    row("profile_isolation",!separate.load(id,w,seed,p,empty,1)&&!separate.blocked&&!empty.inventory&&!empty.awards,"separate synthetic profile");
    reportIo.close(f);
}
#endif

#if JK_DEV_TOOLS
static void runEndingIntegration259(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag259-ending-integration.csv","w");if(!f)return;
    reportIo.print(f,"age,reference_tick,fade,summary,hash,captured,status,credit_card,credit_alpha,scene_black\n");
    Player summit{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    if(!observedEndingReady259()||!dev255::supported(c.pack.world,43,345,260,summit,[](int x,int){return x>=327;})||
       !c.rooms.acquire(c.pack,0,pg,fg,loaded)||!pg){
        reportIo.print(f,"0,0,0,0,0,0,blocked_resources_or_summit,-1,0,0\n");reportIo.close(f);return;
    }
    scroll19.acquire(43);
    Diagnostics hud{};Dust dust{};AnimationPlayer anim{};session09::Stats stats{};
    stats.ticks=3600;stats.jumps=50;stats.falls=5;
    ending232.begin(true);unsigned captured=0;
    constexpr unsigned samples[]={0,271,631,824,1029,1519,1520,1733,2032,2199,2533,2867,3201,3535,3869,4203,4537,4871,5128,5337,5458,5518};
    for(unsigned age:samples){
        if(cancel253())break;
        ending232.tick(age-ending232.age);
        draw(summit,c.pack,pg,fg,anim,dust,nullptr,false,false,age==0,hud,fg!=nullptr,music,stats,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        char name[96];std::snprintf(name,sizeof(name),"jk-shot259-integrated-%04u.rgb565",age);
        bool shot=capture233(name);auto hash=frameHash212();captured+=shot&&hash;
        const auto credit=credits261::sample(ending232.referenceTick());
        reportIo.print(f,"%u,%u,%u,%u,%08x,%u,%s,%d,%u,%u\n",ending232.age,ending232.referenceTick(),ending232.fade(),unsigned(ending232.summary()),unsigned(hash),unsigned(shot),shot&&hash?"observed":"capture_failed",credit.visible?int(credit.index):-1,credit.alpha,credits261::black(ending232.referenceTick()));
        reportIo.flush(f);
    }
    FILE* gate=reportIo.open("jk-diag259-ending-gates.csv","w");
    if(gate){
        const bool ready=ending232.summary()&&captured==sizeof(samples)/sizeof(*samples)&&!cancel253();
        bool saved=false;
        if(ready){
            const int id=26000000+int(sceKernelGetSystemTimeWide()%1000000);
            session10::Store store;Player q=summit;session09::Stats restored{};
            if(!store.load(id,c.pack.world,summit,q,restored,2)&&!store.blocked){
                content240::complete(stats);
                saved=store.save(c.pack.world,summit,stats)&&content240::verifiedVictory(store,stats)&&
                    store.save(c.pack.world,summit,stats)&&content240::verifiedVictory(store,stats);
                session10::Store again;
                saved=saved&&again.load(id,c.pack.world,summit,q,restored,2)&&!polish256::resumable(true,restored);
            }
        }
        reportIo.print(gate,"case,status\nintegrated_samples,%s\nsummary_boundary,%s\nisolated_victory_reload,%s\n",captured==sizeof(samples)/sizeof(*samples)?"observed":"incomplete",ready?"pass":"blocked",saved?"pass":ready?"fail":"blocked");
        reportIo.close(gate);
    }
    ending232={};reportIo.close(f);
}
#endif

#if JK_DEV_TOOLS
// Full main-renderer path including mixer output; no capture/I/O in timing window.
// Synthetic summit only; no live controller or personal save.
// Compare identical reference ticks with RAM and resident scene pages. Readback
// and warm-up stay outside the full ending timing run.
static void runEndingResidencyAB288(RuntimeAssets& c,CampaignMusic& music,bool equipped=false){
    using namespace platformer;
    FILE* f=reportIo.open(equipped?"jk-diag293-wear-residency.csv":"jk-diag288-ending-residency.csv","w");if(!f)return;
    reportIo.print(f,"age,ram_hash,vram_hash,ram_cpu_us,vram_cpu_us,ram_ge_us,vram_ge_us,resident,status\n");
    Player summit{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    if((equipped&&availableEndingWear291()!=cinematic_wear::all)||!vram212.available()||!observedEndingReady259()||!dev255::supported(c.pack.world,43,345,260,summit,[](int x,int){return x>=327;})||
       !c.rooms.acquire(c.pack,0,pg,fg,loaded)||!pg){
        reportIo.print(f,"0,0,0,0,0,0,0,0,blocked_resources\n");reportIo.close(f);return;
    }
    scroll19.acquire(43);
    Diagnostics hud{};Dust dust{};AnimationPlayer anim{};session09::Stats st{};
    st.ticks=3600;st.jumps=50;st.falls=5;
    const unsigned oldDisabled=gameSettings.disabledOutfits;
    if(equipped){gameSettings.disabledOutfits=0;st.inventory|=1;st.awards|=dialogue20::shoes|perf232::victoryFlag;}
    const bool oldVram=endingVramEnabled,oldTiming=endingTiming260;
    constexpr unsigned samples[]={0,271,631,824,1029,1519,1520,1733,2032,2199,2533,2867,3201,3535,3869,4203,4537,4871,5128,5337,5458,5518};
    endingTiming260=true;
    for(unsigned age:samples){
        if(cancel253())break;
        unsigned hash[2]{},cpu[2]{},ge[2]{};bool resident=false;
        for(unsigned arm=0;arm<2;++arm){
            endingVramEnabled=arm!=0;invalidate233();ending232.begin(true);ending232.tick(age);
            // Restore the measured 0.91 single-frame preparation path.
            // Keep the stronger actual-residency assertion below.
            draw(summit,c.pack,pg,fg,anim,dust,nullptr,false,false,true,hud,fg!=nullptr,music,st,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();
            const auto d=draw(summit,c.pack,pg,fg,anim,dust,nullptr,false,false,false,hud,fg!=nullptr,music,st,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
            hash[arm]=frameHash212();cpu[arm]=d.cpu;ge[arm]=d.ge;
            if(arm)resident=vram212.key()==render_cache::VramPages::endingKey&&
                vram212.get(0,liveSky259->background)==vram212.slot(0)&&
                vram212.get(1,liveSky259->midground)==vram212.slot(1)&&
                (!fg||vram212.get(2,fg)==vram212.slot(2));
        }
        const bool visible=!blackSkip266||credits261::black(ending232.referenceTick())<255u;
        const bool match=hash[0]&&hash[0]==hash[1]&&(!visible||resident);
        reportIo.print(f,"%u,%08x,%08x,%u,%u,%u,%u,%u,%s\n",age,hash[0],hash[1],cpu[0],cpu[1],ge[0],ge[1],unsigned(resident),match?"pass":"fail");
        if(!match){char name[96];std::snprintf(name,sizeof(name),equipped?"jk-shot293-wear-ab-%04u.rgb565":"jk-shot288-ending-%04u.rgb565",age);capture233(name);}
    }
    gameSettings.disabledOutfits=oldDisabled;endingVramEnabled=oldVram;endingTiming260=oldTiming;ending232={};invalidate233();reportIo.close(f);
}
static void runEndingRun260(RuntimeAssets& c,CampaignMusic& music,bool equipped=false){
    using namespace platformer;
    FILE* f=reportIo.open(equipped?"jk-diag293-wear-run.csv":"jk-diag260-ending-run.csv","w");if(!f)return;
    reportIo.print(f,"case,frames,expected,elapsed_us,missed_vblanks,cpu_sum_us,ge_sum_us,cpu_max_us,ge_max_us,gu_max_bytes,free_before,free_after,audio_blocks,audio_errors,audio_request,audio_last_id,status,cap_draws,shoe_draws\n");
    Player summit{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    if((equipped&&availableEndingWear291()!=cinematic_wear::all)||!observedEndingReady259()||!dev255::supported(c.pack.world,43,345,260,summit,[](int x,int){return x>=327;})||
       !c.rooms.acquire(c.pack,0,pg,fg,loaded)||!pg){
        reportIo.print(f,"ending,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,blocked_resources_or_summit,0,0\n");reportIo.close(f);return;
    }
    scroll19.acquire(43);
    Diagnostics hud{};Dust dust{};AnimationPlayer anim{};session09::Stats sample{};
    sample.ticks=3600;sample.jumps=50;sample.falls=5;
    const unsigned oldDisabled=gameSettings.disabledOutfits;
    if(equipped){gameSettings.disabledOutfits=0;sample.inventory|=1;sample.awards|=dialogue20::shoes|perf232::victoryFlag;}
    ending232.begin(true);
    const unsigned expected=ending232.summaryTick()+1;
    const auto audioBefore=music.audit260();
    if(endingMusic240)music.start(4,23);
    endingTiming260=true;
    sceDisplayWaitVblankStart();auto prevV=sceDisplayGetVcount();
    const auto started=sceKernelGetSystemTimeWide();
    const unsigned freeBefore=unsigned(sceKernelTotalFreeMemSize());
    unsigned frames=0,missed=0,maxCpu=0,maxGe=0,maxList=0,capDraws=0,shoeDraws=0;uint64_t cpu=0,ge=0;
    struct Phase {unsigned frames=0,missed=0,maxCpu=0,maxGe=0;uint64_t cpu=0,ge=0;};
    std::array<Phase,5> phases{};
    for(unsigned age=0;age<expected&&!cancel253();++age){
        if(age)ending232.tick(1);
        auto d=draw(summit,c.pack,pg,fg,anim,dust,nullptr,false,false,age==0,hud,fg!=nullptr,music,sample,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();
        const auto vb=sceDisplayGetVcount();const unsigned delta=unsigned(vb-prevV);if(delta>1)missed+=delta-1;prevV=vb;
        capDraws+=endingWearDraws291[0];shoeDraws+=endingWearDraws291[1];
        ++frames;cpu+=d.cpu;ge+=d.ge;maxCpu=std::max(maxCpu,d.cpu);maxGe=std::max(maxGe,d.ge);maxList=std::max(maxList,d.commandBytes);
        const auto tick=ending232.referenceTick();
        auto& ph=phases[ending232.summary()?4:credits261::black(tick)==255u?3:tick>=credits261::first?2:tick>=274?1:0];
        ++ph.frames;ph.missed+=delta>1?delta-1:0;ph.cpu+=d.cpu;ph.ge+=d.ge;ph.maxCpu=std::max(ph.maxCpu,d.cpu);ph.maxGe=std::max(ph.maxGe,d.ge);
    }
    const auto elapsed=uint64_t(sceKernelGetSystemTimeWide()-started);
    const unsigned freeAfter=unsigned(sceKernelTotalFreeMemSize());const auto audioAfter=music.audit260();
    endingTiming260=false;
    const bool complete=frames==expected&&ending232.summary();
    reportIo.print(f,"ending,%u,%u,%llu,%u,%llu,%llu,%u,%u,%u,%u,%u,%u,%u,%d,%d,%s,%u,%u\n",frames,expected,
        static_cast<unsigned long long>(elapsed),missed,static_cast<unsigned long long>(cpu),static_cast<unsigned long long>(ge),maxCpu,maxGe,maxList,freeBefore,freeAfter,
        unsigned(audioAfter.blocks-audioBefore.blocks),unsigned(audioAfter.errors-audioBefore.errors),audioAfter.request,audioAfter.lastId,complete?"observed_complete":"incomplete",capDraws,shoeDraws);
    reportIo.close(f);
    if(FILE* report=reportIo.open(equipped?"jk-diag293-wear-phases.csv":"jk-diag288-ending-phases.csv","w")){
        reportIo.print(report,"phase,frames,missed_vblanks,cpu_sum_us,ge_sum_us,cpu_max_us,ge_max_us,residency_enabled\n");
        const char* names[]={"opening","camera","credits","black","summary"};
        for(unsigned i=0;i<phases.size();++i){const auto& ph=phases[i];reportIo.print(report,"%s,%u,%u,%llu,%llu,%u,%u,%u\n",names[i],ph.frames,ph.missed,static_cast<unsigned long long>(ph.cpu),static_cast<unsigned long long>(ph.ge),ph.maxCpu,ph.maxGe,unsigned(endingVramEnabled&&vram212.available()));}
        reportIo.close(report);
    }
    music.stop();ending232={};gameSettings.disabledOutfits=oldDisabled;
    // Use the existing menu path and isolated completed Stats; no personal state mutation.
    if(!equipped&&complete&&!cancel253()){
        const auto oldMenu=menu13;const bool oldSaved=saved10;
        menu13.go(experience13::Menu::Main);saved10=true;content240::complete(sample);
        draw(c.pack.spawn,c.pack,nullptr,nullptr,anim,dust,nullptr,true,false,false,hud,false,music,sample,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        const bool shot=capture233("jk-shot260-ending-menu.rgb565");
        FILE* g=reportIo.open("jk-diag260-ending-menu.csv","w");
        if(g){reportIo.print(g,"case,status\ncompleted_menu,%s\n",shot&&polish256::mainAction(true,sample,false)==polish256::MainAction::StartNew?"observed":"blocked");reportIo.close(g);}
        saved10=oldSaved;menu13=oldMenu;
    }
}
#endif

#if JK_DEV_TOOLS
static void runCreditAB262(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag262-credit-ab.csv","w");if(!f)return;
    reportIo.print(f,"card,phase,alpha,old_hash,new_hash,match,status\n");
    Player summit{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    if(!observedEndingReady259()||!uiFonts201||!dev255::supported(c.pack.world,43,345,260,summit,[](int x,int){return x>=327;})||!c.rooms.acquire(c.pack,0,pg,fg,loaded)||!pg){
        reportIo.print(f,"-1,0,0,0,0,0,blocked_resources\n");reportIo.close(f);return;
    }
    Diagnostics hud{};Dust dust{};AnimationPlayer anim{};session09::Stats st{};
    for(unsigned card=0;card<credits261::count&&!cancel253();++card){
        for(unsigned phase:{30u,167u,credits261::cardTicks-30}){
            const unsigned tick=credits261::first+card*credits261::cardTicks+phase;
            uint32_t hashes[2]{};
            for(unsigned arm=0;arm<2;++arm){
                creditBatch262=arm!=0;ending232.begin(true);ending232.tick(tick-cinematic257::preview::firstTick);
                draw(summit,c.pack,pg,fg,anim,dust,nullptr,false,false,false,hud,fg!=nullptr,music,st,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();hashes[arm]=frameHash212();
                if(arm&&hashes[0]!=hashes[1]){char path[96];std::snprintf(path,sizeof(path),"jk-shot262-credit-%u-%u.rgb565",card,phase);capture233(path);}
            }
            const bool match=hashes[0]&&hashes[0]==hashes[1];
            reportIo.print(f,"%u,%u,%u,%08x,%08x,%u,%s\n",card,phase,credits261::sample(tick).alpha,unsigned(hashes[0]),unsigned(hashes[1]),unsigned(match),match?"pass":"mismatch");reportIo.flush(f);
        }
    }
    reportIo.close(f);
    FILE* p=reportIo.open("jk-diag262-credit-perf.csv","w");
    if(p){
        reportIo.print(p,"card,arm,frames,cpu_p95_us,ge_p95_us,gu_max_bytes,missed_vblanks\n");
        endingTiming260=true;
        for(unsigned card:{0u,2u,3u})for(unsigned arm=0;arm<2&&!cancel253();++arm){
            creditBatch262=arm!=0;ending232.begin(true);ending232.tick(credits261::first+card*credits261::cardTicks+167-cinematic257::preview::firstTick);
            perf212::Window window{};unsigned maxList=0;
            sceDisplayWaitVblankStart();auto last=sceKernelGetSystemTimeWide();auto vb=sceDisplayGetVcount();
            for(unsigned i=0;i<72&&!cancel253();++i){
                const auto d=draw(summit,c.pack,pg,fg,anim,dust,nullptr,false,false,false,hud,fg!=nullptr,music,st,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();
                const auto now=sceKernelGetSystemTimeWide();const auto next=sceDisplayGetVcount();
                if(i>=12){window.add(uint32_t(now-last),d.ge,d.cpu,next-vb);maxList=std::max(maxList,d.commandBytes);}
                last=now;vb=next;
            }
            reportIo.print(p,"%u,%u,%u,%u,%u,%u,%u\n",card,arm,window.count,
                         unsigned(perf212::Window::quantile(window.cpu,window.count,95)),
                         unsigned(perf212::Window::quantile(window.ge,window.count,95)),maxList,window.missed);
            reportIo.flush(p);
        }
        endingTiming260=false;reportIo.close(p);
    }
    creditBatch262=true;ending232={};
}
#endif

