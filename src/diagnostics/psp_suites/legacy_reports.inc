static void runExtra221(RuntimeAssets& c,int campaign,const std::array<unsigned char,64>& zones,CampaignMusic& music,int channel,bool presentationOnly=false){
    char prefix[64],path[96];int fd=-1;
    for(unsigned i=0;i<1000;++i){std::snprintf(prefix,sizeof(prefix),"jk-diag250-%03u",i);std::snprintf(path,sizeof(path),"%s-summary.csv",prefix);fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);if(fd>=0||errno!=EEXIST)break;}
    if(fd<0)return;
    bool ok=Hardware16::writeFormat(fd,"suite,status,detail\nrender,%s,jk-auto250 CSV\n",presentationOnly?"skipped":perfBenchStatus212==1?"processed":perfBenchStatus212==2?"cancelled":"error");
    auto row=[&](const char* suite,const char* status,const char* detail){ok=Hardware16::writeFormat(fd,"%s,%s,%s\n",suite,status,detail)&&ok;};
    auto stop=[](){sceKernelCheckCallback();SceCtrlData p{};sceCtrlPeekBufferPositive(&p,1);return exitRequested||powerEvents13.load()!=0||bool(p.Buttons&PSP_CTRL_CIRCLE);};
    auto w=c.pack.world;w.controlProfile11=profile11;
    row("campaign",campaign==4&&w.roomCount==43&&w.terrain12&&profile11?"pass":"blocked","expected campaign 4; terrain and original controls");
    if((!presentationOnly&&perfBenchStatus212!=1)||stop()){row("remaining","blocked","render cancelled or failed");close(fd);return;}
    if(campaign!=4||w.roomCount!=43||!w.terrain12||!profile11){row("remaining","blocked","wrong campaign or terrain");close(fd);return;}
    if(!presentationOnly){
    std::snprintf(path,sizeof(path),"%s-physics.csv",prefix);int trfd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
    bool traceOK=trfd>=0;if(traceOK)traceOK=Hardware16::writeFormat(trfd,"case,tick,screen,x_q8,y_q8,vx_q8,vy_q8,grounded,charge,recovery,animation,frame,sprite,left,right,jump,valid_body\n");
    unsigned trials222=0;
    auto trial=[&](const char* name,platformer::Player p,unsigned held,int direction,bool slope,unsigned count,int pattern=0){
        mark222(name,"begin");progress222(name,80+trials222*6/16,trials222,16);
        auto local=w;local.slopeFidelity022=slope;AnimationPlayer anim{};bool valid=true;unsigned n=0;
        for(unsigned t=0;t<count&&!stop()&&traceOK;++t){auto prev=p;local.tick12=t;auto in=diagnostic221::input(t,held,direction);
            if(pattern==1&&t>=held)in={}; // release all buttons together
            if(pattern==2)in={false,t>=60,false}; // remain splatted until intentional input
            platformer::step(p,in,local);bool body=platformer::validBody(local,p);valid&=body;
            anim.advance(p,c.pack,prev.x,!prev.grounded&&p.grounded,prev.vx&&p.vx&&((prev.vx<0)!=(p.vx<0))&&!p.grounded);
            traceOK=Hardware16::writeFormat(trfd,"%s,%u,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%d,%d,%d,%d\n",name,t,w.roomCount-platformer::roomOf(p),p.x,p.y,p.vx,p.vy,int(p.grounded),p.charge,p.recovery,unsigned(anim.state),anim.frame,animation18::selected(c.pack,p,anim,true,profile11),int(in.left),int(in.right),int(in.jump),int(body));++n;
            if(!body)break;
        }
        const char* status=!traceOK?"error":!valid?"invalid_body":n!=count?"blocked":"observed";
        row(name,status,"trajectory only; compare with PC reference");mark222(name,status);++trials222;
    };
    platformer::Player seed=c.pack.spawn;
    if(platformer::validSpawn(w,seed.x/platformer::unit,seed.y/platformer::unit)&&traceOK){
        for(unsigned hold:{1u,12u,36u}){char name[32];std::snprintf(name,sizeof(name),"jump_%u",hold);trial(name,seed,hold,1,false,150);}
        trial("walk_collision",seed,0,1,false,180);
        trial("jump_release_right",seed,12,1,false,150,1);
        trial("jump_release_left",seed,12,-1,false,150,1);
        auto drop=seed;drop.y-=4*platformer::unit;drop.grounded=false;drop.vy=w.physics.terminal;
        if(platformer::validBody(w,drop))trial("hard_fall_wake",drop,0,0,false,120,2);else row("hard_fall_wake","blocked","invalid injected start");
    }else row("jump_walk","blocked","no valid spawn or trace file");
    for(int mat:{int(platformer::Terrain12::Ice),int(platformer::Terrain12::FloorRise),int(platformer::Terrain12::FloorFall)}){
        const char* name=mat==platformer::Terrain12::Ice?"ice":mat==platformer::Terrain12::FloorRise?"slope_rise":"slope_fall";
        platformer::Player start{};if(stop()||!traceOK||!diagnostic221::surface(w,mat,start)){row(name,"blocked","no supported surface found");continue;}
        if(mat==platformer::Terrain12::Ice){for(int dir:{-1,1}){auto p=start;p.vx=dir*896;trial(dir<0?"ice_left":"ice_right",p,0,0,false,60);}}
        else {int dir=mat==platformer::Terrain12::FloorRise?-1:1;char label[48];for(bool experimental:{false,true}){std::snprintf(label,sizeof(label),"%s_%s",name,experimental?"experimental":"baseline");trial(label,start,0,dir,experimental,100);}}
    }
    platformer::Player snowStart{};if(!stop()&&traceOK&&diagnostic221::surface(w,platformer::Terrain12::Snow,snowStart)){for(unsigned hold:{6u,7u,10u}){char name[32];std::snprintf(name,sizeof(name),"snow_%u",hold);trial(name,snowStart,hold,0,false,100);}}else row("snow","blocked","no grounded snow surface found");
    if(trfd>=0&&close(trfd)!=0)traceOK=false;
    row("physics_csv",traceOK?"written":"error","Q8 positions and animation state");
    mark222("physics","finished");
    progress222("AUDIO",86);mark222("audio","begin");
    // Real audio API acceptance and music state sampling, not acoustic waveform verification.
    if(channel>=0&&hasSfx10&&!stop()){
        std::snprintf(path,sizeof(path),"%s-audio.csv",prefix);int afd=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
        if(afd>=0){bool audioOK=Hardware16::writeFormat(afd,"kind,id,elapsed_ms,result\n");
            music.stop();for(int id=0;id<4&&!stop();++id){char label[32];std::snprintf(label,sizeof(label),"sfx_%d",id);mark222(label,"begin");progress222(label,86,unsigned(id),4);for(int i=0;i<120&&sceAudioGetChannelRestLen(channel)>0&&!stop();++i)sceKernelDelayThread(10000);if(stop())break;
                int rc=sceAudioOutput(channel,PSP_AUDIO_VOLUME_MAX*25/100,sfx10+id*sfxSamples10);audioOK=Hardware16::writeFormat(afd,"sfx,%d,0,%d\n",id,rc)&&rc>=0&&audioOK;mark222(label,rc>=0?"accepted":"error");}
            bool seen[256]{};music.setVolume(25);unsigned zonesTotal=1,zonesDone=0;
            for(int i=0;i<w.roomCount;++i){if(!seen[zones[i]]){seen[zones[i]]=true;++zonesTotal;}}
            std::memset(seen,0,sizeof(seen));
            auto musicTrial=[&](int z){char label[32];std::snprintf(label,sizeof(label),"music_%d",z);mark222(label,"begin");
                if(z<0)music.menu();else music.start(campaign,z);auto t=sceKernelGetSystemTimeWide();
                for(int j=0;j<8&&!stop();++j){progress222(label,87+zonesDone*7/zonesTotal,zonesDone,zonesTotal);sceKernelDelayThread(250000);char desc[96];music.describe(desc,sizeof(desc),false);audioOK=Hardware16::writeFormat(afd,"music,%d,%u,%s\n",z,unsigned((sceKernelGetSystemTimeWide()-t)/1000),desc)&&audioOK;}
                mark222(label,stop()?"cancelled":"sampled");++zonesDone;
            };
            if(!stop())musicTrial(-1);
            for(int i=0;i<w.roomCount&&!stop();++i){int z=zones[i];if(seen[z])continue;seen[z]=true;musicTrial(z);}
            music.stop();if(close(afd)!=0)audioOK=false;row("audio",audioOK?"observed":"error","SFX enqueue and zone mixer samples; no loop or waveform assertion");
        }else row("audio","error","cannot create CSV");
    }else row("audio","blocked","channel unavailable or cancelled");
    mark222("audio","finished");progress222("SAVE READBACK",94);mark222("save","begin");
    // No use of live Store or save worker. Unique filenames isolated by diagnostic prefix.
    if(!stop()){
        session10::Store test;test.key=session09::fingerprint(w,c.pack.spawn);std::snprintf(test.prefix,sizeof(test.prefix),"%s-test",prefix);
        session09::Stats st{};st.ticks=1;bool good=test.save(w,seed,st);st.ticks=2;good=test.save(w,seed,st)&&good;
        for(int i=0;i<2;++i){char f[96];test.path(f,sizeof(f),i);session10::Store::Rec rec{};good=(safe14::readRecord(f,rec)==safe14::Valid&&rec[1]==test.key&&rec.back()==test.checksum(rec)&&rec[10]==unsigned(i+1))&&good;}
        row("save_write_readback",good?"pass":"fail","two real Memory Stick writes and checksums; isolated files");
    }else row("save_write_readback","blocked","cancelled");
    mark222("save","finished");progress222("NPC AND RAVEN LOGIC",95);mark222("npc_raven","begin");
    // Exercise the actual conversation state machine with synthetic trigger contact, not a real playthrough.
    if(npcData20&&!stop()){
        std::snprintf(path,sizeof(path),"%s-npc.csv",prefix);int nf=open(path,O_WRONLY|O_CREAT|O_EXCL,0666);
        if(nf>=0){bool good=Hardware16::writeFormat(nf,"kind,id,screen,tick,page,revealed,flags,frame_u,frame_v,result\n");unsigned activated=0,ravens=0;
            const auto& data=*npcData20;
            for(unsigned i=0;i<dialogue20::npcCount&&!stop();++i){const auto& npc=data.npcs[i];dialogue20::Conversation convo{};uint32_t flags=0;
                unsigned t=0;for(;t<std::min(10000u,unsigned(npc.delay)+2)&&convo.active<0&&!stop();++t)
                    convo.tick(data,npc.screen,npc.triggerX,npc.triggerY,16,24,flags,1234);
                if(convo.active<0){Hardware16::writeFormat(nf,"npc,%u,%u,%u,0,0,%u,0,0,no_quote_at_home_progress\n",i,unsigned(npc.screen),t,unsigned(flags));convo={};flags=43u<<16;
                    for(t=0;t<std::min(10000u,unsigned(npc.delay)+2)&&convo.active<0&&!stop();++t)convo.tick(data,npc.screen,npc.triggerX,npc.triggerY,16,24,flags,1234);}
                // Survey all progress gates without changing the real campaign dialogue rules.
                for(unsigned progress=npc.screen;progress<=43&&!stop();++progress){dialogue20::Conversation probe{};uint32_t f=progress<<16;for(unsigned k=0;k<=npc.delay+1u;++k)probe.tick(data,npc.screen,npc.triggerX,npc.triggerY,16,24,f,1234);
                    Hardware16::writeFormat(nf,"npc_gate,%u,%u,%u,%d,0,%u,0,0,%s\n",i,unsigned(npc.screen),progress,probe.quote,unsigned(f),probe.active==int(i)?"eligible":"no_quote");}
                if(convo.active==int(i)){++activated;for(unsigned a=0;a<512&&convo.active>=0&&!stop();++a){auto* text=convo.text(data,0);auto* es=convo.text(data,1);if(!text||!es){good=false;break;}
                    const auto& fr=dialogue20::frameAt(npc.talk,npc.talkCount,convo.talkTick);
                    good=Hardware16::writeFormat(nf,"npc,%u,%u,%u,%u,%u,%u,%u,%u,page\n",i,unsigned(npc.screen),t,convo.page,convo.revealed(data),unsigned(flags),unsigned(fr.u),unsigned(fr.v))&&good;
                    convo.tick(data,npc.screen,npc.triggerX,npc.triggerY,16,24,flags,1234);convo.advance(data,0,flags);++t;}
                    if(convo.active>=0)good=false;
                }else good=Hardware16::writeFormat(nf,"npc,%u,%u,%u,0,0,%u,0,0,blocked\n",i,unsigned(npc.screen),t,unsigned(flags))&&good;
            }
            uint32_t flags=0;
            for(unsigned i=0;i<dialogue20::ravenCount&&!stop();++i){const auto& p=data.perches[i];if(!dialogue20::tickRaven(data,p.screen,int(p.x)-1,int(p.y)-1,16,24,flags))break;++ravens;
                raven210::Flight flight{};flight.begin(i,p);for(unsigned t=0;t<120&&flight.visible(p.screen,flags)&&!stop();++t){good=Hardware16::writeFormat(nf,"raven,%u,%u,%u,0,0,%u,%u,%u,flight\n",i,unsigned(p.screen),t,unsigned(flags),flight.u(),flight.v())&&good;flight.tick(p.screen,flags);}
            }
            bool ring=false;if(ravens==dialogue20::ravenCount&&!stop()){const auto& perch=data.perches[dialogue20::ravenCount-1];const auto rect=dialogue20::ringRect(perch);ring=dialogue20::tickRing(data,perch.screen,rect.x,rect.y,16,24,flags)&&(flags&dialogue20::goldRing)&&!dialogue20::tickRing(data,perch.screen,rect.x,rect.y,16,24,flags);}
            row("raven_ring",ring?"pass":"fail","last perch ring pickup and duplicate guard; synthetic contacts");
            if(close(nf)!=0)good=false;
             row("npc_dialogue_logic",good&&activated==dialogue20::npcCount?"observed":"partial","synthetic trigger and page progression only");
            row("raven_logic",good&&ravens==dialogue20::ravenCount?"observed":"partial","synthetic perch contacts and animation samples only");
        }else row("npc_raven","error","cannot create trace");
    }else row("npc_raven","blocked","sidecar absent or cancelled");
    mark222("npc_raven","finished");
    }else row("previous_suites","skipped","unchanged physics audio and NPC baseline; presentation only");
    progress222("ENDING PREDICATE",96);mark222("ending","begin");
    bool endingOK=fidelity022::endingEligible(42,336,true)&&!fidelity022::endingEligible(42,335,true)&&!fidelity022::endingEligible(41,336,true)&&!fidelity022::endingEligible(42,336,false);
    row("ending_predicate",stop()?"blocked":endingOK?"pass":"fail","four boundary cases; separate cinematic preview follows");
    bool previewOK=false;
    if(presentationOnly&&!stop()){
        const auto prior=location11;const bool oldHud=hudPreview252;hudPreview252=true;
        platformer::Player p{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
        if(dev255::supported(w,2,240,260,p)&&c.rooms.acquire(c.pack,w.roomCount-2,pg,fg,loaded)){
            scroll19.acquire(2);Diagnostics hud{};Dust dust{};AnimationPlayer anim{};session09::Stats sample{};
            location11={};location11.notifyKnown=true;location11.tick(2,true);for(int t=0;t<60;++t)location11.tick(2,true);
            draw(p,c.pack,pg,fg,anim,dust,nullptr,false,false,true,hud,fg!=nullptr,music,sample,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();const bool first=capture233("jk-shot257-location-discovery.rgb565");
            location11.tick(1,true);location11.tick(2,true);for(int t=0;t<60;++t)location11.tick(2,true);
            draw(p,c.pack,pg,fg,anim,dust,nullptr,false,false,false,hud,fg!=nullptr,music,sample,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();const bool again=capture233("jk-shot257-location-return.rgb565");
            row("location_visual",first&&again&&location11.small?"observed":"blocked","actual title renderer; inspect casing and placement");
        }else row("location_visual","blocked","no supported room 2 position or resource load");
        location11=prior;hudPreview252=oldHud;
    }
    if(presentationOnly){
        const auto oldMenu=menu13;const bool oldSaved=saved10;
        menu13.go(experience13::Menu::Main);saved10=true;
        Diagnostics hud{};Dust dust{};AnimationPlayer anim{};session09::Stats sample{};
        const auto captureMenu=[&](const char* path){draw(c.pack.spawn,c.pack,nullptr,nullptr,anim,dust,nullptr,true,false,false,hud,false,music,sample,false,false);sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();return capture233(path);};
        const bool before=!stop()&&captureMenu("jk-shot257-menu-active.rgb565")&&polish256::mainAction(true,sample,false)==polish256::MainAction::Resume;
        content240::complete(sample);
        const bool after=!stop()&&captureMenu("jk-shot257-menu-completed.rgb565")&&polish256::mainAction(true,sample,false)==polish256::MainAction::StartNew;
        row("victory_menu_guard",before&&after?"observed":"blocked","shared action predicate and actual renderer; not a controller-driven victory");
        saved10=oldSaved;menu13=oldMenu;
        row("unchanged_ending","skipped","camera reference changed; extended scene integration still pending");
        row("report",ok?"processed":"error","targeted presentation evidence");close(fd);return;
    }
    if(!stop()&&endingOK){
        using namespace platformer;Player summit{};bool found=false;
        for(int x=336-bodyWidth/unit/2;x<=roomWidth-bodyWidth/unit&&!found;++x)for(int y=roomHeight-bodyHeight/unit;y>=0;--y)if(validSpawn(w,x,y)){summit.x=x*unit;summit.y=y*unit;summit.grounded=true;found=true;break;}
        const uint16_t* pg=nullptr;const uint16_t* fg=nullptr;bool loaded=false;
        if(found&&c.rooms.acquire(c.pack,0,pg,fg,loaded)){
            scroll19.acquire(43);Diagnostics noHud{};Dust noDust{};AnimationPlayer anim{};session09::Stats demo{};demo.ticks=3600;demo.jumps=50;demo.falls=5;
            // UI captures outside all performance windows; synthetic HUD value explicitly identified.
            const auto oldMenu252=menu13;const auto oldProgress252=gameSettings.progress;const bool oldFps252=gameSettings.fps;const unsigned oldTimer257=gameSettings.timer;
            const auto oldMeter252=fps252;const unsigned oldTitle252=titleFrames14,oldPrompt252=titlePromptTicks211,oldPress252=titlePress252;const bool oldPressed252=titlePressed252;
            hudPreview252=true;gameSettings.fps=true;gameSettings.progress=ui20::Progress::Height;fps252.tenth=599;
            draw(summit,c.pack,pg,fg,anim,noDust,nullptr,false,false,true,noHud,fg!=nullptr,music,demo,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();capture233("jk-shot250-hud-preview.rgb565");
            demo.ticks=3690;
            for(unsigned timerMode=0;timerMode<3&&!stop();++timerMode){
                gameSettings.timer=timerMode;
                draw(summit,c.pack,pg,fg,anim,noDust,nullptr,false,false,false,noHud,fg!=nullptr,music,demo,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
                char shot[64];std::snprintf(shot,sizeof(shot),"jk-shot257-timer-%u.rgb565",timerMode);capture233(shot);
            }
            gameSettings.timer=oldTimer257;demo.ticks=3600;
            hudPreview252=false;gameSettings.progress=oldProgress252;gameSettings.fps=oldFps252;fps252=oldMeter252;
            menu13.go(experience13::Menu::Title);titlePressed252=false;titlePromptTicks211=0;
            for(unsigned t:{0u,60u,120u,136u,160u,190u}){if(stop())break;titleFrames14=std::min(t,hud252::readyTicks);titlePromptTicks211=t>160?t-160:0;
                draw(summit,c.pack,nullptr,nullptr,anim,noDust,nullptr,true,false,false,noHud,false,music,demo,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();char name[96];std::snprintf(name,sizeof(name),"jk-shot250-title-%03u.rgb565",t);capture233(name);}
            menu13=oldMenu252;titleFrames14=oldTitle252;titlePromptTicks211=oldPrompt252;titlePress252=oldPress252;titlePressed252=oldPressed252;
            // Visual audit of each wearable with synthetic ownership, never a personal save.
            const unsigned oldDisabled=gameSettings.disabledOutfits;gameSettings.disabledOutfits=0;
            const char* outfitShots[]={"base","cap","shoes","crown","all"};
            for(unsigned k=0;k<5&&!stop();++k){session09::Stats look=demo;
                if(k==1||k==4)look.inventory|=1;
                if(k==2||k==4)look.awards|=dialogue20::shoes;
                if(k==3||k==4)look.awards|=perf232::victoryFlag;
                AnimationPlayer pose{};pose.advance(summit,c.pack,summit.x,false,false);
                draw(summit,c.pack,pg,fg,pose,noDust,nullptr,false,false,k==0,noHud,fg!=nullptr,music,look,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
                char shot[96];std::snprintf(shot,sizeof(shot),"jk-shot250-outfit-%s.rgb565",outfitShots[k]);capture233(shot);
            }
            gameSettings.disabledOutfits=oldDisabled;
            ending232.begin();if(endingMusic240)music.start(4,23);unsigned rendered=0;uint32_t hashes[3]{};
            while(!stop()&&rendered<content240::Ending::summaryAt+90){
                anim.advance(summit,c.pack,summit.x,false,false);ending232.tick(1);draw(summit,c.pack,pg,fg,anim,noDust,nullptr,false,false,rendered==0,noHud,fg!=nullptr,music,demo,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();++rendered;
                if(rendered==180||rendered==360||rendered==540||rendered==600||rendered==611||rendered==623||rendered==813||rendered==824||rendered==836||rendered==933||rendered==944||rendered==956||rendered==969){char shot[96];std::snprintf(shot,sizeof(shot),"jk-shot250-ending-%03u.rgb565",rendered);sceDisplayWaitVblankStart();capture233(shot);}
                if(rendered==60||rendered==300||rendered==content240::Ending::summaryAt){sceDisplayWaitVblankStart();hashes[rendered==60?0:rendered==300?1:2]=frameHash212();char shot[96];std::snprintf(shot,sizeof(shot),"jk-shot250-ending-%03u.rgb565",rendered);capture233(shot);}
            }
            previewOK=rendered==content240::Ending::summaryAt+90&&ending232.summary()&&hashes[0]&&hashes[1]&&hashes[2]&&hashes[0]!=hashes[2];
            bool victoryOK=false;if(previewOK){session10::Store test;test.key=session09::fingerprint(w,c.pack.spawn);std::snprintf(test.prefix,sizeof(test.prefix),"%s-victory",prefix);content240::complete(demo);victoryOK=test.save(w,summit,demo)&&content240::verifiedVictory(test,demo);}
            row("victory_save_isolated",victoryOK?"pass":"fail","actual Memory Stick record; flags, counters and checksum read back; no personal save");
            int ef=open("jk-diag250-ending.csv",O_WRONLY|O_CREAT|O_TRUNC,0666);if(ef>=0){Hardware16::writeFormat(ef,"frames,summary,hash60,hash300,hashSummary,isolated_save_verified,original_art\n%u,%u,%08x,%08x,%08x,%u,%u\n",rendered,unsigned(ending232.summary()),unsigned(hashes[0]),unsigned(hashes[1]),unsigned(hashes[2]),unsigned(victoryOK),unsigned(endingArt240));close(ef);}
            ending232={};if(endingMusic240)music.stop();
        }
    }
    {int f=open("jk-diag250-outfits.csv",O_WRONLY|O_CREAT|O_TRUNC,0666);if(f>=0){Hardware16::writeFormat(f,"item,regular_loaded,ending_loaded\ncap,%u,%u\ncrown,%u,%u\nshoes,%u,%u\n",unsigned(outfitReady251[0]),unsigned(endingOutfitReady251[0]),unsigned(outfitReady251[1]),unsigned(endingOutfitReady251[1]),unsigned(outfitReady251[2]),unsigned(endingOutfitReady251[2]));close(f);}}
    row("ending_cinematic",previewOK?"observed":"blocked","summit epilogue preview; measured flight phases integrated; camera and full choreography not exact");mark222("ending","finished");
    row("save_corruption_recovery","see_audit256","candidate isolated fault injection in jk-diag256-audit.csv");row("texture_fidelity","partial","A/B hashes and performance CSV; no PC golden image");row("menu_silence","partial","UI calls removed; no acoustic verification");
    row("report",ok?"processed":"error","processed is not all tests passed");if(close(fd)!=0)ok=false;
    mark222("report",ok?"closed":"error");progress222("REPORTS WRITTEN - CLEANUP",97);
}

// Select exactly the same suite as the historical main-loop dispatcher.
