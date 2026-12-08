#if JK_DEV_TOOLS
// Two independent fixed input replays per room, no teleport or reset within a
// replay. Sample actual room rendering after movement. This is not a route.
static void runStress266(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag266-stress.csv","w");if(!f)return;
    reportIo.print(f,"start_screen,pattern,ticks,valid_ticks,ground_ticks,jumps,landings,room_changes,states_mask,sprite_mask,hash_first,hash_repeat,render_samples,render_errors,status\n");
    auto w=c.pack.world;w.parity253=true;w.controlProfile11=true;w.slopeFidelity022=true;
    if(referenceTerrainReady253){w.terrain12=&referenceTerrain253;w.rows=referenceTerrain253.rows[0].data();}
    const unsigned oldMode=perfMode212;const bool oldFocus=focus253;perfMode212=1;focus253=true;invalidate233();
    Diagnostics hud{};Dust dust{};session09::Stats stats{};
    for(int screen=1;screen<=w.roomCount&&!cancel253();++screen)for(unsigned pattern=0;pattern<2&&!cancel253();++pattern){
        Player seed{};
        if(!dev255::supported(w,screen,240,260,seed)){
            reportIo.print(f,"%d,%u,0,0,0,0,0,0,0,0,0,0,0,0,no_spawn\n",screen,pattern);continue;
        }
        uint32_t hashes[2]{};unsigned counts[2]{},valid=0,ground=0,jumps=0,landings=0,changes=0,states=0,samples=0,errors=0;uint64_t sprites=0;
        for(unsigned arm=0;arm<2&&!cancel253();++arm){
            Player p=seed;AnimationPlayer a{};uint32_t hash=2166136261u,rng=0x26613abdu+unsigned(screen)*31+pattern;
            for(unsigned tick=0;tick<720;++tick){
                if((tick%32)==0&&cancel253())break;
                rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
                const unsigned phase=tick%120;
                Input in=pattern==0?perf212::input(tick):Input{bool((rng>>4)&1)&&phase<60,phase>=60,bool(phase>=12&&phase<12+unsigned(screen%36))};
                const auto prev=p;w.tick12=tick;step(p,in,w);++counts[arm];
                const bool ok=validBody(w,p);
                if(!ok)break;
                a.advance(p,c.pack,prev.x,!prev.grounded&&p.grounded,prev.vx&&p.vx&&((prev.vx<0)!=(p.vx<0))&&!p.grounded);
                a.sceneTick=tick+1;
                const unsigned sprite=animation18::selected(c.pack,p,a,true,true);
                hash=perf230::mixPlayer(hash,p);
                for(int n:{int(p.knocked253),p.verticalResidual253,p.positionResidual253,int(p.iceResidual254),int(p.iceAccelResidual254),int(p.windLatch254),p.lastWindRoom254,int(p.gravityRemainder253),int(a.state),int(a.frame),int(sprite)})hash=perf230::mix(hash,uint32_t(n));
                if(arm==0){
                    ++valid;ground+=p.grounded;jumps+=prev.grounded&&!p.grounded&&p.vy<0;landings+=!prev.grounded&&p.grounded;
                    changes+=roomOf(p)!=roomOf(prev);
                    if(unsigned(a.state)<32)states|=1u<<unsigned(a.state);
                    if(sprite<assets::maxSprites)sprites|=uint64_t(1)<<sprite;else ++errors;
                    if(tick%120==119||tick==0){
                        const auto shown=scenePose(p);const int room=shown.room;
                        const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
                        if(room<0||room>=w.roomCount||!c.rooms.acquire(c.pack,room,page,front,loaded)||!page)++errors;
                        else{
                            scroll19.acquire(w.roomCount-room);
                            draw(shown,c.pack,page,front,a,dust,nullptr,false,false,loaded,hud,front!=nullptr,music,stats,false,false);
                            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
                            if(frameHash212())++samples;else ++errors;
                        }
                    }
                }
            }
            hashes[arm]=hash;
        }
        const bool pass=counts[0]==720&&counts[1]==720&&valid==720&&hashes[0]==hashes[1]&&errors==0&&samples==7;
        reportIo.print(f,"%d,%u,%u,%u,%u,%u,%u,%u,%08x,%016llx,%08x,%08x,%u,%u,%s\n",screen,pattern,counts[0],valid,ground,jumps,landings,changes,states,static_cast<unsigned long long>(sprites),unsigned(hashes[0]),unsigned(hashes[1]),samples,errors,pass?"pass":cancel253()?"cancelled":"investigate");reportIo.flush(f);
    }
    perfMode212=oldMode;focus253=oldFocus;invalidate233();scroll19.clear();c.rooms.clear();reportIo.close(f);
}
static void runAudio266(int campaign,const std::array<unsigned char,64>& zones,CampaignMusic& music){
    diagnostic::runAudioAudit(campaign,zones,music,reportIo,cancel253);
}
static void runBlackAB266(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag266-black-ab.csv","w");if(!f)return;
    reportIo.print(f,"age,base_hash,optimized_hash,base_gu_bytes,optimized_gu_bytes,status\n");
    Player p{};const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
    if(!observedEndingReady259()||!dev255::supported(c.pack.world,43,345,260,p,[](int x,int){return x>=327;})||!c.rooms.acquire(c.pack,0,page,front,loaded)||!page){
        reportIo.print(f,"0,0,0,0,0,blocked\n");reportIo.close(f);return;
    }
    Diagnostics hud{};Dust dust{};AnimationPlayer a{};session09::Stats st{};
    endingTiming260=true;
    for(unsigned age:{5217u,5218u,5337u,5458u,5518u}){
        if(cancel253())break;
        uint32_t hash[2]{};unsigned lists[2]{};
        for(unsigned arm=0;arm<2;++arm){
            blackSkip266=arm!=0;ending232.begin(true);ending232.tick(age);
            auto d=draw(p,c.pack,page,front,a,dust,nullptr,false,false,false,hud,front!=nullptr,music,st,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();hash[arm]=frameHash212();lists[arm]=d.commandBytes;
        }
        reportIo.print(f,"%u,%08x,%08x,%u,%u,%s\n",age,unsigned(hash[0]),unsigned(hash[1]),lists[0],lists[1],hash[0]&&hash[0]==hash[1]?"pass":"mismatch");
    }
    endingTiming260=false;blackSkip266=true;ending232={};reportIo.close(f);
}
#endif

#if JK_DEV_TOOLS
static void runMotion268(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag268-motion.csv","w");if(!f)return;
    reportIo.print(f,"screen,mode,ticks,valid_ticks,physics_hash,visual_changes,airborne_ticks,rendered,missed_vblanks,status\n");
    auto w=c.pack.world;w.parity253=true;w.controlProfile11=true;w.slopeFidelity022=true;
    if(referenceTerrainReady253){w.terrain12=&referenceTerrain253;w.rows=referenceTerrain253.rows[0].data();}
    const unsigned old=motion268;const bool oldFocus=focus253;focus253=true;
    Diagnostics hud{};Dust dust{};session09::Stats st{};
    for(int screen:{1,3,9,15,25,29,39,43}){
        if(cancel253())break;
        Player seed{};
        if(!dev255::supported(w,screen,240,260,seed)){
            reportIo.print(f,"%d,0,0,0,0,0,0,0,0,no_spawn\n",screen);continue;
        }
        uint32_t baseline=0;
        for(unsigned mode=0;mode<4&&!cancel253();++mode){
            motion268=mode;Player p=seed;AnimationPlayer a{};
            uint32_t hash=2166136261u;unsigned ticks=0,valid=0,changes=0,air=0,rendered=0,missed=0;
            int lastX=0,lastY=0;bool lastAir=false;
            sceDisplayWaitVblankStart();auto prevV=sceDisplayGetVcount();
            for(unsigned t=0;t<180&&!cancel253();++t){
                auto prev=p;w.tick12=t;step(p,perf212::input(t),w);++ticks;
                if(!validBody(w,p))break;
                ++valid;
                a.advance(p,c.pack,prev.x,!prev.grounded&&p.grounded,!p.grounded&&prev.vx&&p.vx&&((prev.vx<0)!=(p.vx<0)));
                hash=perf230::mixPlayer(hash,p);hash=perf230::mix(hash,animation18::selected(c.pack,p,a,true,true));
                const auto shown=scenePose(p);const auto pose=animation18::presentation(shown.player,a,mode);
                const auto& sf=c.pack.sprites[animation18::selected(c.pack,p,a,true,true)];
                const int localY=pose.y+bodyHeight-shown.room*roomHeight*unit;
                const auto origin=animation18::spriteOrigin(pose.x+bodyWidth/2,localY,a.left?sf.width-sf.pivotX:sf.pivotX,sf.pivotY,mode==3);
                const int x=screenPixels(origin.x),y=screenPixels(origin.y);
                if(!p.grounded){++air;if(lastAir&&(x!=lastX||y!=lastY))++changes;}
                lastAir=!p.grounded;lastX=x;lastY=y;
                const int room=shown.room;const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
                if(room<0||room>=w.roomCount||!c.rooms.acquire(c.pack,room,page,front,loaded)||!page)break;
                scroll19.acquire(w.roomCount-room);
                draw(shown,c.pack,page,front,a,dust,nullptr,false,false,loaded,hud,front!=nullptr,music,st,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();
                const auto vb=sceDisplayGetVcount();const unsigned delta=unsigned(vb-prevV);if(delta>1)missed+=delta-1;prevV=vb;++rendered;
            }
            if(mode==0)baseline=hash;
            const bool ok=ticks==180&&valid==180&&rendered==180&&hash==baseline;
            reportIo.print(f,"%d,%u,%u,%u,%08x,%u,%u,%u,%u,%s\n",screen,mode,ticks,valid,unsigned(hash),changes,air,rendered,missed,ok?"pass":cancel253()?"cancelled":"investigate");reportIo.flush(f);
        }
    }
    motion268=old;focus253=oldFocus;reportIo.close(f);
    FILE* g=reportIo.open("jk-diag268-raven.csv","w");if(!g)return;
    reportIo.print(g,"stage,screen,anchor_x,anchor_y,old_top,new_top,flight_top,hash,shot,status\n");
    if(!npcData20){reportIo.print(g,"0,0,0,0,0,0,0,0,0,blocked_no_dialogue\n");reportIo.close(g);return;}
    for(unsigned i=0;i<dialogue20::ravenCount&&!cancel253();++i){
        const auto& perch=npcData20->perches[i];Player p{};
        const uint16_t *page=nullptr,*front=nullptr;bool loaded=false;
        if(!dev255::supported(w,perch.screen,240,260,p)||!c.rooms.acquire(c.pack,w.roomCount-perch.screen,page,front,loaded)||!page){
            reportIo.print(g,"%u,%u,%u,%u,0,0,0,0,0,blocked_no_room\n",i,unsigned(perch.screen),unsigned(perch.x),unsigned(perch.y));continue;
        }
        ravenFlight210.reset();st.awards=i<<26;AnimationPlayer a{};scroll19.acquire(perch.screen);
        draw(scenePose(p),c.pack,page,front,a,dust,nullptr,false,false,true,hud,front!=nullptr,music,st,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        char path[96];std::snprintf(path,sizeof(path),"jk-shot268-raven-%02u.rgb565",i);
        const auto hash=frameHash212();const bool shot=capture233(path);
        raven210::Flight flight;flight.begin(i,perch);
        reportIo.print(g,"%u,%u,%u,%u,%d,%d,%d,%08x,%u,%s\n",i,unsigned(perch.screen),unsigned(perch.x),unsigned(perch.y),int(perch.y)-32,raven210::centeredTop(perch.y,32),flight.y,unsigned(hash),unsigned(shot),hash&&shot&&flight.y==raven210::centeredTop(perch.y,32)?"observed":"investigate");reportIo.flush(g);
    }
    ravenFlight210.reset();scroll19.clear();c.rooms.clear();invalidate233();reportIo.close(g);
}
#endif

#if JK_DEV_TOOLS
// All captures use the actual draw path. Synthetic UI ages are not controller
// events; report them separately from gameplay-state animation observations.
static void runPresentation272(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;using M=experience13::Menu;
    FILE* f=reportIo.open("jk-diag272-ui.csv","w");
    FILE* a=reportIo.open("jk-diag272-animation.csv","w");
    FILE* clips=reportIo.open("jk-diag272-clips.csv","w");
    if(!f||!a||!clips){if(f)reportIo.close(f);if(a)reportIo.close(a);if(clips)reportIo.close(clips);return;}
    reportIo.print(f,"sequence,tick,page,logo_offset,logo_alpha,prompt_alpha,intro_alpha,pause_age,hash,shot,status\n");
    reportIo.print(a,"scenario,tick,screen,x_q8,y_q8,vx_q8,vy_q8,ground,charge,recovery,state,frame,frame_tick,state_age,selected,flip,valid,hash,shot\n");
    reportIo.print(clips,"state,frame,cell,pack_ticks,effective_ticks,loop,u,v,w,h,pivot_x,pivot_y\n");
    for(unsigned k=0;k<7;++k){const auto state=static_cast<assets::AnimationId>(k);const auto& clip=c.pack.animations[k];
        for(unsigned i=0;i<clip.count;++i){const auto& z=clip.frames[i];const auto& p=c.pack.sprites[z.cell];
            reportIo.print(clips,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",k,i,unsigned(z.cell),unsigned(z.ticks),animation18::frameDuration(c.pack,state,i),unsigned(clip.loop),unsigned(p.u),unsigned(p.v),unsigned(p.width),unsigned(p.height),unsigned(p.pivotX),unsigned(p.pivotY));}}
    reportIo.close(clips);
    const auto oldMenu=menu13;const auto oldCfg=gameSettings;
    const auto oldLocation=location11;const auto oldConversation=conversation20;const auto oldRaven=ravenFlight210;
    const bool oldSaved=saved10,oldTitlePressed=titlePressed252,oldFocus=focus253;
    const unsigned oldTitle=titleFrames14,oldPrompt=titlePromptTicks211,oldPress=titlePress252,oldIntro=introAge202,oldPause=pauseAge203,oldMotion=motion268,oldMode=perfMode212;
    focus253=true;motion268=3;perfMode212=0;location11={};conversation20={};ravenFlight210.reset();
    gameSettings.fps=false;gameSettings.battery=false;
    auto w=c.pack.world;w.parity253=true;w.controlProfile11=true;w.slopeFidelity022=true;
    Player seed=c.pack.spawn;Diagnostics hud{};Dust dust{};session09::Stats st{};AnimationPlayer pose{};
    auto snapshot=[&](const char* seq,unsigned t,bool withRoom,bool shot){
        if(cancel253())return;
        const auto p=scenePose(seed);const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
        if(withRoom){const int room=p.room;if(!c.rooms.acquire(c.pack,room,pg,fg,loaded)||!pg){reportIo.print(f,"%s,%u,%u,0,0,0,0,0,0,0,blocked_room\n",seq,t,unsigned(menu13.page));return;}scroll19.acquire(w.roomCount-room);}
        draw(p,c.pack,pg,fg,pose,dust,nullptr,true,false,loaded,hud,fg!=nullptr,music,st,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        const auto hash=frameHash212();bool captured=false;
        if(shot){char path[96];std::snprintf(path,sizeof(path),"jk-shot272-%s-%04u.rgb565",seq,t);captured=capture233(path);}
        reportIo.print(f,"%s,%u,%u,%d,%u,%u,%u,%u,%08x,%u,%s\n",seq,t,unsigned(menu13.page),hud252::logoOffset(titleFrames14),hud252::logoAlpha(titleFrames14),titlePressed252?hud252::pressAlpha(titlePress252):hud252::idleAlpha(titlePromptTicks211),ui202::introAlpha(introAge202),pauseAge203,unsigned(hash),unsigned(captured),hash&&(!shot||captured)?"observed":"error");
    };
    menu13.go(M::Title);titlePressed252=false;
    for(unsigned t=0;t<=hud252::readyTicks+60&&!cancel253();++t){titleFrames14=std::min(t,hud252::readyTicks);titlePromptTicks211=t>hud252::readyTicks?t-hud252::readyTicks:0;snapshot("title",t,false,t%20==0||t==119||t==121||t==159);}
    titlePressed252=true;titleFrames14=hud252::readyTicks;
    for(unsigned t=0;t<hud252::pressTicks&&!cancel253();++t){titlePress252=t;snapshot("press_start",t,false,t%8==0);}
    titlePressed252=false;menu13.go(M::Intro);
    for(unsigned t=0;t<=unsigned(ui202::introTicks)&&!cancel253();++t){introAge202=t;snapshot("intro",t,t>=ui202::introTextEnd,t%30==0||t==59||t==359||t==419);}
    menu13.back=M::Main;menu13.slotBack=M::Main;menu13.extrasBack=M::Main;menu13.confirmBack=M::Main;
    for(auto page:{M::Main,M::Options,M::Controls,M::Graphics,M::Audio,M::InGame,M::Confirm,M::Extras,M::Inventory,M::Credits,M::Attribution,M::Summary}){
        if(cancel253())break;
        menu13.go(page);
        char name[48];std::snprintf(name,sizeof(name),"main_page_%02u",unsigned(page));
        for(int i=0;i<menu13.entries()&&!cancel253();++i){menu13.selected=i;snapshot(name,unsigned(i),false,i==0||i==menu13.entries()-1);}}
    menu13.go(M::Pause);
    for(unsigned t=0;t<=60&&!cancel253();++t){pauseAge203=t;snapshot("pause_open",t,true,t==0||t==7||t==8||t==16||t==32||t==60);}
    menu13.back=M::Pause;menu13.extrasBack=M::Pause;menu13.slotBack=M::Pause;menu13.confirmBack=M::Pause;
    for(auto page:{M::Options,M::Controls,M::Graphics,M::Audio,M::InGame,M::Extras,M::Inventory,M::Credits,M::Attribution,M::Summary,M::Confirm}){
        menu13.go(page);char name[48];std::snprintf(name,sizeof(name),"pause_page_%02u",unsigned(page));snapshot(name,0,true,true);}
    // Record the current abrupt close separately; do not invent a fade.
    {const auto p=scenePose(seed);const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
     if(!cancel253()&&c.rooms.acquire(c.pack,p.room,pg,fg,loaded)&&pg){draw(p,c.pack,pg,fg,pose,dust,nullptr,false,false,loaded,hud,fg!=nullptr,music,st,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();const auto hash=frameHash212();const bool shot=capture233("jk-shot272-pause-closed.rgb565");
        reportIo.print(f,"pause_closed,0,-1,0,0,0,0,0,%08x,%u,%s\n",unsigned(hash),unsigned(shot),hash&&shot?"observed":"error");}}
    // Tick-level real animation selection for representative independent input
    // streams. Record actual visible cell, not just nominal clip index.
    for(unsigned scenario=0;scenario<8&&!cancel253();++scenario){
        Player p=seed;AnimationPlayer anim{};unsigned last=UINT32_MAX;const unsigned n=scenario==0?2500:scenario==1?240:360;
        for(unsigned t=0;t<n&&!cancel253();++t){
            Input in{};
            if(scenario==1)in.right=t<120;
            else if(scenario>=2){const unsigned hold=scenario==2?1:scenario==3?12:36;in.jump=t<hold;in.right=(scenario==4||scenario==6)&&t<90;in.left=(scenario==5||scenario==7)&&t<90;if(scenario>=6&&t>=180)in.right=true;}
            const auto prev=p;w.tick12=t;step(p,in,w);const bool ok=validBody(w,p);
            if(ok)anim.advance(p,c.pack,prev.x,!prev.grounded&&p.grounded,prev.vx&&p.vx&&((prev.vx<0)!=(p.vx<0))&&!p.grounded);
            const auto cell=animation18::selected(c.pack,p,anim,true,true);uint32_t hash=0;bool shot=false;
            if(ok&&cell!=last){const auto shown=scenePose(p);const int room=shown.room;const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
                if(c.rooms.acquire(c.pack,room,pg,fg,loaded)&&pg){scroll19.acquire(w.roomCount-room);draw(shown,c.pack,pg,fg,anim,dust,nullptr,false,false,loaded,hud,fg!=nullptr,music,st,false,false);
                    sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();hash=frameHash212();
                    // One image for each newly observed cell per scenario, bounded count.
                    if(t<120||scenario==0){char path[96];std::snprintf(path,sizeof(path),"jk-shot272-anim-%u-%04u.rgb565",scenario,t);shot=capture233(path);}}}
            reportIo.print(a,"%u,%u,%d,%d,%d,%d,%d,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u,%08x,%u\n",scenario,t,w.roomCount-roomOf(p),p.x,p.y,p.vx,p.vy,unsigned(p.grounded),p.charge,p.recovery,unsigned(anim.state),anim.frame,anim.ticks,anim.stateAge,cell,unsigned(anim.left),unsigned(ok),unsigned(hash),unsigned(shot));
            last=cell;if(!ok)break;
        }
    }
    reportIo.close(f);reportIo.close(a);
    menu13=oldMenu;gameSettings=oldCfg;location11=oldLocation;conversation20=oldConversation;ravenFlight210=oldRaven;
    saved10=oldSaved;titlePressed252=oldTitlePressed;titleFrames14=oldTitle;titlePromptTicks211=oldPrompt;titlePress252=oldPress;introAge202=oldIntro;pauseAge203=oldPause;motion268=oldMotion;perfMode212=oldMode;focus253=oldFocus;
    scroll19.clear();c.rooms.clear();invalidate233();
}
#endif

#if JK_DEV_TOOLS
// Delta only: new layout, third credits page, dialogue timer, and poses absent
// from the previous full sweep. No room stress, music sweep or ending replay.
static void runDelta275(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;using M=experience13::Menu;
    FILE* f=reportIo.open("jk-diag275-delta.csv","w");if(!f)return;
    reportIo.print(f,"case,language,expected,actual,hash,shot,status\n");
    const auto oldMenu=menu13;const auto oldCfg=gameSettings;const auto oldConversation=conversation20;
    const bool oldFocus=focus253,oldPressed=titlePressed252;
    const unsigned oldTitle=titleFrames14,oldIntro=introAge202,oldPrompt=titlePromptTicks211,oldMotion=motion268;
    focus253=true;motion268=3;titleFrames14=hud252::readyTicks;titlePressed252=false;titlePromptTicks211=0;
    gameSettings.fps=false;gameSettings.battery=false;conversation20={};
    Player p=c.pack.spawn;Diagnostics hud{};Dust dust{};AnimationPlayer a{};session09::Stats st{};
    auto capture=[&](const char* name,unsigned language,bool menu,const uint16_t* pg,const uint16_t* fg,unsigned expected,unsigned actual){
        if(cancel253())return;
        draw(scenePose(p),c.pack,pg,fg,a,dust,nullptr,menu,false,true,hud,fg!=nullptr,music,st,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        const auto hash=frameHash212();char path[96];std::snprintf(path,sizeof(path),"jk-shot275-%s-%u.rgb565",name,language);
        const bool shot=capture233(path);
        reportIo.print(f,"%s,%u,%u,%u,%08x,%u,%s\n",name,language,expected,actual,unsigned(hash),unsigned(shot),expected==actual&&hash&&shot?"observed":"investigate");
    };
    for(unsigned lang=0;lang<2&&!cancel253();++lang){
        gameSettings.spanish=lang!=0;menu13.go(M::Title);capture("title",lang,true,nullptr,nullptr,1,1);
        menu13.go(M::Main);capture("main",lang,true,nullptr,nullptr,1,1);
        menu13.go(M::Intro);introAge202=0;capture("intro_logo",lang,true,nullptr,nullptr,1,1);
        menu13.extrasBack=M::Main;menu13.go(M::Credits);
        for(unsigned n=0;n<ui202::creditPages;++n){menu13.creditsPage=int(n);char name[32];std::snprintf(name,sizeof(name),"credits_%u",n);capture(name,lang,true,nullptr,nullptr,n,unsigned(menu13.creditsPage));}
        menu13.go(M::Attribution);capture("attribution",lang,true,nullptr,nullptr,1,1);
    }
    gameSettings.spanish=false;
    const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    if(dev255::supported(c.pack.world,1,240,260,p)&&c.rooms.acquire(c.pack,roomOf(p),pg,fg,loaded)&&pg){
        scroll19.acquire(c.pack.world.roomCount-roomOf(p));
        menu13.extrasBack=M::Pause;menu13.go(M::Credits);menu13.creditsPage=2;capture("pause_credits",0,true,pg,fg,2,2);
        // Synthetic state selection and real draw, not an original trajectory.
        p.grounded=false;p.knocked253=true;p.vy=unit;a={};a.advance(p,c.pack,p.x,false,true);
        capture("knocked_pose",0,false,pg,fg,27,animation18::selected(c.pack,p,a,true,true));
        p.grounded=true;p.knocked253=false;p.recovery=60;a={};a.advance(p,c.pack,p.x,true,false);
        capture("splat_pose",0,false,pg,fg,26,animation18::selected(c.pack,p,a,true,true));
        p.recovery=0;a.advance(p,c.pack,p.x,false,false);
        capture("recover_exit",0,false,pg,fg,19,animation18::selected(c.pack,p,a,true,true));
    }else reportIo.print(f,"pose_samples,0,3,0,0,0,blocked_room\n");
    if(npcData20&&!cancel253()){
        for(unsigned i=0;i<dialogue20::npcCount;++i){
            const auto& n=npcData20->npcs[i];dialogue20::Conversation conv{};uint32_t flags=43u<<16;
            unsigned ticks=0,lines=0,lastPage=0;bool started=false,valid=true;
            for(;ticks<24000&&!cancel253();++ticks){
                conv.tick(*npcData20,n.screen,n.triggerX,n.triggerY,18,26,flags,17,0);
                if(conv.active==int(i)){started=true;if(conv.page!=lastPage){++lines;lastPage=conv.page;}valid&=conv.quote>=0;}
                else if(started){++lines;break;}
            }
            reportIo.print(f,"npc_auto_%u,0,1,%u,0,0,%s\n",i,unsigned(started&&conv.active<0&&valid&&lines),started&&conv.active<0&&valid&&lines?"pass":"blocked_or_investigate");
            reportIo.print(f,"npc_ticks_%u,0,0,%u,0,0,measured\n",i,ticks);
        }
    }else reportIo.print(f,"npc_auto,0,4,0,0,0,blocked_no_dialogue\n");
    reportIo.close(f);menu13=oldMenu;gameSettings=oldCfg;conversation20=oldConversation;focus253=oldFocus;titlePressed252=oldPressed;titleFrames14=oldTitle;introAge202=oldIntro;titlePromptTicks211=oldPrompt;motion268=oldMotion;
    scroll19.clear();c.rooms.clear();invalidate233();
}
#endif

#if JK_DEV_TOOLS
static void runRing276(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;using namespace dialogue20;
    FILE* f=reportIo.open("jk-diag276-ring.csv","w");if(!f)return;
    reportIo.print(f,"case,stage,x,y,w,h,hash,shot,status\n");
    if(!npcData20){reportIo.print(f,"data,0,0,0,0,0,0,0,blocked\n");reportIo.close(f);return;}
    const auto& d=*npcData20;const auto& perch=d.perches[ravenCount-1];const auto r=ringRect(perch);
    auto check=[&](const char* name,uint32_t flags,bool ok){reportIo.print(f,"%s,%u,%d,%d,%d,%d,0,0,%s\n",name,unsigned((flags&ravenMask)>>26),r.x,r.y,r.w,r.h,ok?"pass":"fail");};
    uint32_t flags=12u<<26;
    check("before_final",flags,!ringVisible(flags)&&!tickRing(d,r.screen,r.x,r.y,18,26,flags));
    flags=13u<<26;check("final_home",flags,ringVisible(flags));
    check("wrong_screen",flags,!tickRing(d,r.screen-1,r.x,r.y,18,26,flags));
    check("left_edge",flags,!tickRing(d,r.screen,r.x-18,r.y,18,26,flags));
    check("top_edge",flags,!tickRing(d,r.screen,r.x,r.y-26,18,26,flags));
    check("pickup_before_flee",flags,tickRing(d,r.screen,r.x,r.y,18,26,flags)&&((flags&ravenMask)>>26)==13);
    check("duplicate",flags,!ringVisible(flags)&&!tickRing(d,r.screen,r.x,r.y,18,26,flags));
    check("flee_after_pickup",flags,tickRaven(d,r.screen,int(perch.x)-1,int(perch.y)-1,18,26,flags)&&((flags&ravenMask)>>26)==14);
    flags=14u<<26;check("pickup_after_flee",flags,tickRing(d,r.screen,r.x,r.y,18,26,flags));
    check("trade_no_respawn",(13u<<26)|shoes,!ringVisible((13u<<26)|shoes));
    Player p{};const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    if(!dev255::supported(c.pack.world,r.screen,240,260,p)||!c.rooms.acquire(c.pack,c.pack.world.roomCount-r.screen,pg,fg,loaded)||!pg){reportIo.print(f,"visual,0,0,0,0,0,0,0,blocked_room\n");reportIo.close(f);return;}
    const auto oldFlight=ravenFlight210;const unsigned oldMotion=motion268;motion268=3;scroll19.acquire(r.screen);
    Diagnostics hud{};Dust dust{};AnimationPlayer a{};session09::Stats st{};
    for(unsigned i=0;i<4&&!cancel253();++i){
        ravenFlight210.reset();st.awards=(i==0?13u:14u)<<26;
        if(i==2)st.awards|=goldRing;
        if(i==3){st.awards=13u<<26|goldRing;}
        draw(scenePose(p),c.pack,pg,fg,a,dust,nullptr,false,false,true,hud,fg!=nullptr,music,st,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        const auto hash=frameHash212();char path[96];std::snprintf(path,sizeof(path),"jk-shot276-ring-%u.rgb565",i);const bool shot=capture233(path);
        reportIo.print(f,"visual_%u,%u,%d,%d,%d,%d,%08x,%u,%s\n",i,unsigned((st.awards&ravenMask)>>26),r.x,r.y,r.w,r.h,unsigned(hash),unsigned(shot),hash&&shot?"observed":"error");
    }
    ravenFlight210=oldFlight;motion268=oldMotion;scroll19.clear();c.rooms.clear();invalidate233();reportIo.close(f);
}
#endif

#if JK_DEV_TOOLS
// Targeted regression: actual imported trigger rectangles and body dimensions,
// supported positions, natural timer progression and snapshots in both languages.
// Deliberate placement is not a natural route replay; no user saves are written.
static void runNpcTriggerAudit(RuntimeAssets& c, CampaignMusic& music){
    using namespace platformer;
    using M=experience13::Menu;
    FILE* f=reportIo.open("jk-diag-npc-trigger.csv","w");
    if(!f)return;
    reportIo.print(f,"case,npc,screen,language,x,y,quote,ticks,lines,hash,shot,status\n");
    const auto oldMenu=menu13;
    const auto oldCfg=gameSettings;
    const auto oldConversation=conversation20;
    const bool oldFocus=focus253;
    const unsigned oldMode=perfMode212;
    focus253=true;perfMode212=0;invalidate233();
    gameSettings.fps=false;gameSettings.battery=false;
    Diagnostics hud{};Dust dust{};session09::Stats stats{};
    for(unsigned lang=0;lang<2&&!cancel253();++lang){
        gameSettings.spanish=lang!=0;
        menu13.go(M::Main);conversation20={};
        AnimationPlayer a{};
        draw(scenePose(c.pack.spawn),c.pack,nullptr,nullptr,a,dust,nullptr,true,false,true,hud,false,music,stats,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        char path[80];std::snprintf(path,sizeof(path),"jk-shot-npc-footer-%u.rgb565",lang);
        const auto hash=frameHash212();const bool shot=capture233(path);
        reportIo.print(f,"footer,-1,0,%u,0,0,-1,0,0,%08x,%u,%s\n",lang,unsigned(hash),unsigned(shot),hash&&shot?"captured":"capture_failed");
        if(!npcData20){reportIo.print(f,"resources,-1,0,%u,0,0,-1,0,0,0,0,blocked_missing_dialogue\n",lang);break;}
        const auto& data=*npcData20;const auto& w=c.pack.world;
        const int bw=width253(w)/unit,bh=height253(w)/unit;
        for(unsigned i=0;i<dialogue20::npcCount&&!cancel253();++i){
            const auto& n=data.npcs[i];Player p{};
            const bool found=dev255::supported(w,n.screen,n.x,n.y,p,[&](int x,int y){
                return dialogue20::touches(n,n.screen,x,y,bw,bh);
            });
            if(!found){
                reportIo.print(f,"contact,%u,%u,%u,0,0,-1,0,0,0,0,blocked_no_supported_contact\n",i,unsigned(n.screen),lang);
                continue;
            }
            const int room=roomOf(p),x=p.x/unit,y=p.y/unit-room*roomHeight;
            const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
            if(!c.rooms.acquire(c.pack,room,pg,fg,loaded)||!pg){
                reportIo.print(f,"contact,%u,%u,%u,%d,%d,-1,0,0,0,0,blocked_room\n",i,unsigned(n.screen),lang,x,y);
                continue;
            }
            scroll19.acquire(n.screen);
            // Fresh isolated state: high progress allows every NPC to speak.
            conversation20={};uint32_t flags=43u<<16;
            const unsigned other=n.screen==43?42u:unsigned(n.screen)+1;
            conversation20.tick(data,other,x,y,bw,bh,flags,17,lang);
            const bool wrongScreen=conversation20.active<0;
            conversation20={};int quote=-1;unsigned ticks=0,lines=0;
            bool delayOK=true,finished=false,gotShot=false,attemptedShot=false;uint32_t shotHash=0;
            for(;ticks<24000&&!cancel253();++ticks){
                conversation20.tick(data,n.screen,x,y,bw,bh,flags,17,lang);
                if(ticks<n.delay&&conversation20.active>=0)delayOK=false;
                if(ticks==n.delay&&conversation20.active!=int(i))delayOK=false;
                if(conversation20.active==int(i)){
                    quote=conversation20.quote;lines=std::max(lines,conversation20.page+1);
                    if(!attemptedShot&&conversation20.revealed(data)>=3){
                        attemptedShot=true;
                        AnimationPlayer pose{};pose.advance(p,c.pack,p.x,false,false);
                        stats.awards=flags;
                        draw(scenePose(p),c.pack,pg,fg,pose,dust,nullptr,false,false,true,hud,fg!=nullptr,music,stats,false,false);
                        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
                        shotHash=frameHash212();
                        std::snprintf(path,sizeof(path),"jk-shot-npc-trigger-%u-%u.rgb565",i,lang);
                        gotShot=capture233(path);
                    }
                }else if(quote>=0){finished=true;break;}
            }
            const bool complete=quote>=0&&unsigned(quote)<data.quoteCount&&lines==data.quotes[quote].count&&finished;
            // Remaining in the same zone must not trigger a second conversation.
            bool latched=complete;
            for(unsigned k=0;k<=n.delay&&latched;++k){
                conversation20.tick(data,n.screen,x,y,bw,bh,flags,17,lang);
                latched=conversation20.active<0;
            }
            // Leaving the zone must clear pending/latched state.
            conversation20.tick(data,other,x,y,bw,bh,flags,17,lang);
            const bool reset=conversation20.active<0&&conversation20.latched<0&&conversation20.pending<0;
            const bool passed=wrongScreen&&delayOK&&complete&&latched&&reset&&gotShot&&shotHash;
            reportIo.print(f,"contact,%u,%u,%u,%d,%d,%d,%u,%u,%08x,%u,%s\n",i,unsigned(n.screen),lang,x,y,quote,ticks,lines,unsigned(shotHash),unsigned(gotShot),passed?"pass":"investigate");
            reportIo.flush(f);
            if(i==1){
                // The screen-9 NPC intentionally has no quote before progress 10.
                dialogue20::Conversation early{};uint32_t earlyFlags=9u<<16;
                for(unsigned k=0;k<=n.delay;++k)early.tick(data,n.screen,x,y,bw,bh,earlyFlags,17,lang);
                const bool quiet=early.active<0;
                reportIo.print(f,"progress9,%u,%u,%u,%d,%d,%d,0,0,0,0,%s\n",i,unsigned(n.screen),lang,x,y,early.quote,quiet?"expected_silence":"unexpected_dialogue");
            }
        }
    }
    reportIo.close(f);
    conversation20=oldConversation;menu13=oldMenu;gameSettings=oldCfg;
    focus253=oldFocus;perfMode212=oldMode;
    scroll19.clear();c.rooms.clear();invalidate233();
}
#endif

#if JK_DEV_TOOLS
static void runMenu277(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;using M=experience13::Menu;
    // Focused changed UI only. Keep reports on disk before screenshot writes.
    const char* log="jk-diag279-ui.csv";
    int fd=open(log,O_WRONLY|O_CREAT|O_APPEND,0666);
    if(fd<0){const int error=errno;reportIoFailure(log,"open",error);mark222("ui279","open_failed");return;}
    bool ok=Hardware16::writeFormat(fd,"page,language,selected,progress,hash,shot,status\n");
    const int closed=close(fd);if(closed!=0)reportIoFailure(log,"close",errno);
    ok=closed==0&&ok;
    if(!ok){mark222("ui279","header_write_or_close_failed");return;}
    const auto oldMenu=menu13;const auto oldCfg=gameSettings;const unsigned oldPause=pauseAge203;
    const auto oldTitle=titleFrames14,oldPrompt=titlePromptTicks211;const bool oldPressed=titlePressed252;
    Player p=c.pack.spawn;AnimationPlayer a{};Diagnostics hud{};Dust dust{};session09::Stats st{};
    st.ticks=222222;st.jumps=157;st.falls=23;
    const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
    const bool roomOk=dev255::supported(c.pack.world,1,240,260,p)&&c.rooms.acquire(c.pack,roomOf(p),pg,fg,loaded)&&pg;
    if(roomOk)scroll19.acquire(c.pack.world.roomCount-roomOf(p));
    pauseAge203=60;titleFrames14=hud252::readyTicks;titlePressed252=false;titlePromptTicks211=0;gameSettings.fps=false;gameSettings.battery=false;
    FILE* layers=reportIo.open("jk-diag295-pause-layers.csv","w");
    if(layers)reportIo.print(layers,"page,language,selected,depth,root_selected,parent_selected,back_ok,hash,shot,status\n");
    FILE* creditLog=reportIo.open("jk-diag297-credit-pages.csv","w");
    if(creditLog)reportIo.print(creditLog,"page,language,paused,credit_page,hash,shot,status\n");
    auto shot=[&](M::Page page,unsigned lang,int sel,unsigned progress,bool layered=false,int creditPage=-1){
        if(cancel253()||!ok)return;
        menu13.back=layered?M::Pause:M::Main;menu13.extrasBack=menu13.back;menu13.confirmBack=menu13.back;
        menu13.go(page);menu13.selected=sel;menu13.creditsPage=creditPage>=0?creditPage:0;
        gameSettings.progress=static_cast<ui20::Progress>(progress);
        const bool pause=menu13.pauseBackdrop();
        if(pause&&!roomOk){mark222("ui279","blocked_room");return;}
        draw(scenePose(p),c.pack,pause?pg:nullptr,pause?fg:nullptr,a,dust,nullptr,true,false,true,hud,pause&&fg!=nullptr,music,st,false,false);
        sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
        const auto hash=frameHash212();char path[96];
        if(creditPage>=0)std::snprintf(path,sizeof(path),"jk-shot297-credit-%02u-%u-%u-%u.rgb565",unsigned(page),lang,unsigned(layered),unsigned(creditPage));
        else std::snprintf(path,sizeof(path),layered?"jk-shot295-pause-%02u-%u-%u-%u.rgb565":"jk-shot279-%02u-%u-%u-%u.rgb565",unsigned(page),lang,unsigned(sel),progress);
        const bool captured=capture233(path);
        if(creditPage>=0){
            if(creditLog){ok=reportIo.print(creditLog,"%u,%u,%u,%d,%08x,%u,%s\n",unsigned(page),lang,unsigned(layered),creditPage,unsigned(hash),unsigned(captured),hash&&captured?"observed":"error")>=0&&ok;
                ok=reportIo.flush(creditLog)==0&&ok;}
            return;
        }
        if(layered){
            const auto stack=pause_ui::stack(menu13);
            auto copy=menu13;const bool popped=pause_ui::pop(copy);
            const bool backOk=stack.count==1?!popped:stack.count>1&&popped&&copy.page==stack.layers[stack.count-2].page&&copy.selected==stack.layers[stack.count-2].selected;
            if(layers){
                ok=reportIo.print(layers,"%u,%u,%d,%u,%d,%d,%u,%08x,%u,%s\n",unsigned(page),lang,sel,stack.count,
                    stack.layers[0].selected,stack.count>1?stack.layers[1].selected:-1,unsigned(backOk),unsigned(hash),unsigned(captured),hash&&captured&&backOk?"observed":"error")>=0&&ok;
                ok=reportIo.flush(layers)==0&&ok;
            }
            return;
        }
        int f=open(log,O_WRONLY|O_CREAT|O_APPEND,0666);
        if(f<0){ok=false;mark222("ui279","append_failed");return;}
        ok=Hardware16::writeFormat(f,"%u,%u,%u,%u,%08x,%u,%s\n",unsigned(page),lang,unsigned(sel),progress,unsigned(hash),unsigned(captured),hash&&captured?"observed":"error");
        ok=close(f)==0&&ok;
        if(!ok)mark222("ui279","write_failed");
    };
    for(unsigned lang=0;lang<2&&!cancel253()&&ok;++lang){
        gameSettings.spanish=lang!=0;
        shot(M::Title,lang,0,0);shot(M::Main,lang,0,0);shot(M::Pause,lang,4,0);
        shot(M::Controls,lang,3,0);
        for(unsigned pr=0;pr<3;++pr)shot(M::InGame,lang,1,pr);
        if(layers){
            struct Sample{M::Page page;int selected;};
            constexpr Sample samples[]={{M::Pause,1},{M::Options,2},{M::Graphics,0},{M::Controls,3},{M::Audio,1},{M::InGame,4},
                {M::Extras,0},{M::Inventory,3},{M::Credits,0},{M::Attribution,0},{M::Summary,0},{M::Confirm,1}};
            for(const auto& sample:samples)shot(sample.page,lang,sample.selected,1,true);
        }
        if(creditLog)for(bool paused:{false,true}){
            for(unsigned cp=0;cp<ui202::creditPages;++cp)shot(M::Credits,lang,0,1,paused,int(cp));
            shot(M::Attribution,lang,0,1,paused,0);
        }
    }
    if(creditLog)ok=reportIo.close(creditLog)==0&&ok;
    if(layers)ok=reportIo.close(layers)==0&&ok;
    menu13=oldMenu;gameSettings=oldCfg;pauseAge203=oldPause;titleFrames14=oldTitle;titlePressed252=oldPressed;titlePromptTicks211=oldPrompt;
    scroll19.clear();c.rooms.clear();invalidate233();mark222("ui279",ok?"processed":"incomplete");
}
#endif


#if JK_DEV_TOOLS
// Visual evidence for foreground ordering and the actual imported secret table.
// Supported poses are synthetic probes, not a proof of route reachability.
static void runLayerSecretAudit(RuntimeAssets& c,CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag-layer-secret.csv","w");
    if(!f)return;
    reportIo.print(f,"case,screen,entry,pose,arm,x,y,foreground,touch,inventory,mode,hash,reference,shot,status\n");
    const auto oldCfg=gameSettings;
    const auto oldMode=perfMode212;
    const bool oldDiag=diag222,oldDma=dmaUpload284,oldFocus=focus253;
    gameSettings.fps=false;gameSettings.battery=false;gameSettings.parallax=true;
    focus253=true;diag222=false;
    Diagnostics hud{};Dust dust{};
    const auto& w=c.pack.world;
    static std::array<Player,43*9> poses{};
    static std::array<bool,43*9> found{},airborne{};
    airborne.fill(false);
    static std::array<uint32_t,43*9> reference{};
    found.fill(false);reference.fill(0);
    for(int screen=1;screen<=43&&!cancel253();++screen){
        for(int i=0;i<9;++i){
            const int tx=80+160*(i%3),ty=60+120*(i/3);
            const int idx=(screen-1)*9+i;
            found[idx]=dev255::supported(w,screen,tx,ty,poses[idx],[&](int x,int y){
                return x>=tx-80&&x<tx+80&&y>=ty-60&&y<ty+60;
            });
            if(!found[idx]){
                int best=100000;
                for(int y=std::max(0,ty-60);y<std::min(roomHeight,ty+60);++y)
                for(int x=std::max(0,tx-80);x<std::min(roomWidth,tx+80);++x){
                    const int score=std::abs(x-tx)+std::abs(y-ty);
                    if(score>=best)continue;
                    Player q{};q.x=x*unit;q.y=((43-screen)*roomHeight+y)*unit;q.grounded=false;
                    if(roomOf(q)!=43-screen||!validBody(w,q))continue;
                    best=score;poses[idx]=q;found[idx]=true;airborne[idx]=true;
                }
            }
        }
    }
    unsigned differences=0;
    for(unsigned arm=0;arm<2&&!cancel253();++arm){
        progress222("LAYERS / SECRETS",arm*45,arm,2);
        music.stop();scroll19.clear();c.rooms.clear();invalidate233();clutRoom231.closeRoom();
        perfMode212=0;dmaUpload284=arm==1&&verifyDmaCopy284<4096>();
        if(arm)clutRoom231.enablePrefetch();
        render_policy::Hybrid policy;
        for(int screen=1;screen<=43&&!cancel253();++screen){
            const int room=43-screen;
            const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
            if(!c.rooms.acquire(c.pack,room,pg,fg,loaded)||!pg){
                reportIo.print(f,"layer,%d,-1,-1,%u,0,0,0,0,0,0,0,0,0,blocked_room\n",screen,arm);
                continue;
            }
            scroll19.acquire(screen);
            const unsigned want=arm?policy.select(screen,controls11::originalSprites(c.pack)&&play254&&vram212.available(),true,false):0u;
            if(want!=perfMode212){perfMode212=want;invalidate233();empty230={};cull232={};}
            if(want&&parallax19::eligible(screen)&&(!scroll19.header()||!prepareClut233(screen,false))){
                policy.reject();perfMode212=0;invalidate233();empty230={};cull232={};
            }
            for(int i=0;i<9&&!cancel253();++i){
                const int idx=(screen-1)*9+i;
                if(!found[idx]){
                    reportIo.print(f,"layer,%d,-1,%d,%u,0,0,%u,0,0,%u,0,0,0,blocked_no_supported_pose\n",screen,i,arm,unsigned(fg!=nullptr),perfMode212);
                    continue;
                }
                const auto p=poses[idx];AnimationPlayer anim{};session09::Stats st{};
                anim.advance(p,c.pack,p.x,false,false);anim.sceneTick=60;
                draw(scenePose(p),c.pack,pg,fg,anim,dust,nullptr,false,false,true,hud,fg!=nullptr,music,st,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
                const auto hash=frameHash212();
                if(!arm)reference[idx]=hash;
                const bool mismatch=arm&&hash!=reference[idx];
                bool shot=false;
                if(!arm|| (mismatch&&differences<64)){
                    char path[96];std::snprintf(path,sizeof(path),"jk-shot-layer-A%u-S%02d-P%02d.rgb565",arm,screen,i);
                    shot=capture233(path);
                    if(mismatch)++differences;
                }
                const char* status=!hash?"hash_failed":!arm&&!shot?"capture_failed":arm&&want!=perfMode212?"hybrid_fallback":mismatch?"pixel_mismatch":airborne[idx]?"airborne_probe_review":"review_required";
                reportIo.print(f,"layer,%d,-1,%d,%u,%d,%d,%u,0,0,%u,%08x,%08x,%u,%s\n",screen,i,arm,p.x/unit,p.y/unit-room*roomHeight,unsigned(fg!=nullptr),perfMode212,unsigned(hash),unsigned(reference[idx]),unsigned(shot),status);
            }
        }
    }
    // Test every imported trigger, including secret walls and collectibles.
    // Render untouched and touched walls, or the same item before/after pickup.
    perfMode212=0;dmaUpload284=false;invalidate233();scroll19.clear();c.rooms.clear();
    if(!hasSpecial15){
        reportIo.print(f,"secret,0,-1,-1,0,0,0,0,0,0,0,0,0,0,blocked_missing_special_data\n");
    }else for(unsigned i=0;i<specialArt15.count&&!cancel253();++i){
        const auto& e=specialArt15.entries[i];const int room=43-e.screen;
        const auto& r=e.rect[0];
        Player contact{},outside{};
        const bool got=dev255::supported(w,e.screen,r.x+r.w/2,r.y+r.h/2,contact,[&](int x,int y){
            Player q{};q.x=x*unit;q.y=(room*roomHeight+y)*unit;
            return special15::touches(e,q,e.screen);
        });
        const bool away=dev255::supported(w,e.screen,r.x+r.w/2,r.y+r.h/2,outside,[&](int x,int y){
            Player q{};q.x=x*unit;q.y=(room*roomHeight+y)*unit;
            return !special15::touches(e,q,e.screen);
        });
        if(!got){
            reportIo.print(f,"secret,%u,%u,-1,0,0,0,0,0,0,0,0,0,0,blocked_no_supported_contact\n",unsigned(e.screen),i);
            continue;
        }
        const uint32_t bit=1u<<e.bit;
        const uint32_t discovered=special15::discover(specialArt15,contact,e.screen,0);
        const bool logic=special15::touches(e,contact,e.screen)&&!special15::touches(e,contact,e.screen==43?42:unsigned(e.screen)+1)&&(discovered&bit)&&special15::discover(specialArt15,contact,e.screen,discovered)==discovered;
        reportIo.print(f,"secret_logic,%u,%u,-1,0,%d,%d,0,1,%u,0,0,0,0,%s\n",unsigned(e.screen),i,contact.x/unit,contact.y/unit-room*roomHeight,unsigned(discovered),logic?"pass":"fail");
        const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
        if(!c.rooms.acquire(c.pack,room,pg,fg,loaded)||!pg){
            reportIo.print(f,"secret,%u,%u,-1,0,0,0,0,0,0,0,0,0,0,blocked_room\n",unsigned(e.screen),i);
            continue;
        }
        scroll19.acquire(e.screen);
        for(unsigned k=0;k<2;++k){
            if(e.kind==0&&!k&&!away){
                reportIo.print(f,"wall,%u,%u,0,0,0,0,0,0,0,0,0,0,0,blocked_no_outside_pose\n",unsigned(e.screen),i);
                continue;
            }
            const Player p=e.kind==0&&!k?outside:contact;
            AnimationPlayer anim{};session09::Stats st{};
            st.inventory=k?discovered:0;
            anim.advance(p,c.pack,p.x,false,false);
            draw(scenePose(p),c.pack,pg,fg,anim,dust,nullptr,false,false,true,hud,fg!=nullptr,music,st,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
            const auto hash=frameHash212();char path[96];
            std::snprintf(path,sizeof(path),"jk-shot-secret-S%02u-E%02u-P%u.rgb565",unsigned(e.screen),i,k);
            const bool shot=capture233(path);
            reportIo.print(f,"%s,%u,%u,%u,0,%d,%d,%u,%u,%u,0,%08x,0,%u,%s\n",e.kind==0?"wall":"item",unsigned(e.screen),i,k,p.x/unit,p.y/unit-room*roomHeight,unsigned(fg!=nullptr),unsigned(special15::touches(e,p,e.screen)),unsigned(st.inventory),unsigned(hash),unsigned(shot),hash&&shot?"review_required":"capture_failed");
        }
    }
    music.stop();invalidate233();clutRoom231.closeRoom();scroll19.clear();c.rooms.clear();
    perfMode212=oldMode;diag222=oldDiag;dmaUpload284=oldDma;focus253=oldFocus;gameSettings=oldCfg;
    reportIo.close(f);
    mark222("layer_secret_audit",cancel253()?"cancelled":"returned_review_required");
}
#endif

#if JK_DEV_TOOLS
static void runTimerVisualAudit(RuntimeAssets& content, CampaignMusic& music) {
    using namespace platformer;
    FILE* report = reportIo.open("jk-diag-timer-visual.csv", "w");
    if (!report)
        return;

    const auto previousSettings = gameSettings;
    const auto previousMode = perfMode212;
    const bool previousPreview = hudPreview252;
    hudPreview252 = true;
    perfMode212 = 0;
    gameSettings.fps = false;
    gameSettings.battery = false;
    gameSettings.progress = ui20::Progress::Off;
    invalidate233();
    reportIo.print(report, "screen,mode,ticks,hash,shot,status\n");

    const Diagnostics diagnostics{};
    const AnimationPlayer animation{};
    const Dust dust{};
    constexpr std::array<uint32_t, 10> sampleTicks{0,59,60,3599,3600,215999,216000,216001,4321234,UINT32_MAX};
    for (int screen : {1, 6, 10}) {
        if (cancel253())
            break;
        const uint16_t *page = nullptr, *front = nullptr;
        Player player{};
        bool loaded = false;
        if (!dev255::supported(content.pack.world, screen, 240, 240, player) ||
            !content.rooms.acquire(content.pack, 43 - screen, page, front, loaded) || !page) {
            reportIo.print(report, "%d,0,0,0,0,blocked_room\n", screen);
            continue;
        }
        scroll19.acquire(screen);
        for (unsigned mode : {0u, 1u, 2u}) {
            if (cancel253())
                break;
            gameSettings.timer = mode;
            for (uint32_t ticks : sampleTicks) {
                if (cancel253())
                    break;
                session09::Stats stats{};
                stats.ticks = ticks;
                draw(scenePose(player), content.pack, page, front, animation, dust, nullptr,
                     false, false, true, diagnostics, front != nullptr, music, stats, false, false);
                sceDisplayWaitVblankStart();
                sceGuSwapBuffers();
                sceDisplayWaitVblankStart();
                const auto hash = frameHash212();
                char path[64];
                std::snprintf(path, sizeof(path), "jk-shot-timer-S%02d-M%u-T%u.rgb565", screen, mode,
                              unsigned(ticks));
                const bool shot = capture233(path);
                reportIo.print(report, "%d,%u,%u,%08x,%u,%s\n", screen, mode, unsigned(ticks), unsigned(hash),
                               unsigned(shot), hash && shot ? "review_required" : "capture_failed");
            }
        }
    }
    gameSettings = previousSettings;
    perfMode212 = previousMode;
    hudPreview252 = previousPreview;
    invalidate233();
    scroll19.clear();
    content.rooms.clear();
    reportIo.close(report);
}

// Fixed-input jump probes for S06, S10 and the Bargainburg region. The
// captures compare PSP renderer paths, with separate PC evidence for fidelity.
static void runChimneyAudit(RuntimeAssets& c,CampaignMusic& music,bool priorityOnly=false){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag-chimney.csv","w");
    if(!f)return;
    reportIo.print(f,"arm,start_screen,seed,direction,charge,tick,physics_screen,display_screen,x_q8,y_q8,vx_q8,vy_q8,mode,hash,reference,shot,status\n");
    constexpr int startScreens[]{6,10,5,7,9,11};
    constexpr unsigned priorityScreenCount=6,maxTicks=96;
    constexpr unsigned routeCount=(priorityScreenCount*6+(std::size(startScreens)-priorityScreenCount)*3)*2*3;
    static uint32_t references[routeCount][maxTicks]{};
    const auto oldCfg=gameSettings;const auto oldMode=perfMode212;
    const bool oldFocus=focus253,oldDiag=diag222,oldDma=dmaUpload284;
    gameSettings.fps=false;gameSettings.battery=false;gameSettings.parallax=true;
    focus253=true;diag222=false;
    auto w=c.pack.world;w.controlProfile11=profile11;w.slopeFidelity022=slopeFidelity022;
    Diagnostics hud{};Dust dust{};unsigned differences=0;
    music.stop();
    for(unsigned arm=0;arm<2&&!cancel253();++arm){
        progress222("ROOM LAYER JUMPS",arm*50,arm,2);
        scroll19.clear();c.rooms.clear();invalidate233();clutRoom231.closeRoom();
        perfMode212=0;dmaUpload284=arm==1&&verifyDmaCopy284<4096>();
        if(arm)clutRoom231.enablePrefetch();
        render_policy::Hybrid policy;
        unsigned route=0;
        const auto screenCount = priorityOnly ? priorityScreenCount : std::size(startScreens);
        for(unsigned screenIndex=0;screenIndex<screenCount&&!cancel253();++screenIndex)
        for(int seed=0;seed<(screenIndex<priorityScreenCount?6:3)&&!cancel253();++seed)
        for(int direction:{-1,1})
        for(unsigned charge:{12u,24u,36u}){
            if(cancel253())break;
            const unsigned id=route++;
            const int start=startScreens[screenIndex];
            const bool priority=screenIndex<priorityScreenCount;
            const int seedX=80+160*(seed%3),seedY=priority?90+180*(seed/3):240;
            Player p{};
            if(!dev255::supported(w,start,seedX,seedY,p)){
                reportIo.print(f,"%u,%d,%d,%d,%u,0,0,0,0,0,0,0,0,0,0,0,blocked_no_seed\n",arm,start,seed,direction,charge);
                continue;
            }
            AnimationPlayer anim{};session09::Stats st{};int prevRoom=roomOf(p);
            for(unsigned tick=0;tick<maxTicks&&!cancel253();++tick){
                const auto old=p;
                const bool held=tick<charge;
                w.tick12=tick;
                step(p,{direction<0,direction>0,held},w);
                anim.advance(p,c.pack,old.x,!old.grounded&&p.grounded,
                    old.vx&&p.vx&&((old.vx<0)!=(p.vx<0))&&!p.grounded);
                anim.sceneTick=tick;st.ticks=tick;
                const int room=roomOf(p),screen=43-room;
                const bool crossed=room!=prevRoom;prevRoom=room;
                if(room<0||room>=w.roomCount||!validBody(w,p)){
                    reportIo.print(f,"%u,%d,%d,%d,%u,%u,%d,0,%d,%d,%d,%d,0,0,0,0,invalid_pose\n",arm,start,seed,direction,charge,tick,screen,p.x,p.y,p.vx,p.vy);
                    break;
                }
                const auto shown=scenePose(p);
                const int displayed=43-shown.room;
                if(roomOf(shown.player)!=shown.room){
                    if(FILE* seam=reportIo.open("jk-diag-scene-owner.csv","a")){
                        reportIo.print(seam,"jump,%u,%u,%u,%d,%d,%d\n",arm,id,tick,screen,displayed,43-roomOf(shown.player));
                        reportIo.close(seam);
                    }
                }
                const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
                if(!c.rooms.acquire(c.pack,room,pg,fg,loaded)||!pg){
                    reportIo.print(f,"%u,%d,%d,%d,%u,%u,%d,%d,%d,%d,%d,%d,0,0,0,0,load_failed\n",arm,start,seed,direction,charge,tick,screen,displayed,p.x,p.y,p.vx,p.vy);
                    break;
                }
                scroll19.acquire(screen);
                bool changed=false;
                const unsigned want=arm?policy.select(screen,controls11::originalSprites(c.pack)&&play254&&vram212.available(),true,false):0u;
                if(want!=perfMode212){perfMode212=want;invalidate233();empty230={};cull232={};changed=true;}
                if(want&&parallax19::eligible(screen)&&(!scroll19.header()||!prepareClut233(screen,false))){
                    policy.reject();perfMode212=0;invalidate233();empty230={};cull232={};changed=true;
                }
                const int predict=render_policy::streamDirection(p.vy,p.y-room*roomHeight*unit,roomHeight*unit);
                scroll19.predict(screen,predict);if(arm)clutRoom231.predict(screen,predict);
                c.rooms.predictDirection(c.pack,room,-predict,true);
                draw(shown,c.pack,pg,fg,anim,dust,nullptr,false,false,loaded||changed,hud,fg!=nullptr,music,st,false,false);
                sceDisplayWaitVblankStart();sceGuSwapBuffers();
                const bool sample=tick%(priority?4:8)==0||tick==charge||crossed||screen!=displayed||(!old.grounded&&p.grounded);
                if(!sample)continue;
                sceDisplayWaitVblankStart();
                const auto hash=frameHash212();if(!arm)references[id][tick]=hash;
                const auto expected=references[id][tick];const bool mismatch=arm&&hash!=expected;
                bool shot=false;
                if((!arm&&(priority||start==17||start==18)&&(tick==charge||tick==charge+8||tick==charge+16||crossed))||(mismatch&&differences<64)){
                    char path[96];std::snprintf(path,sizeof(path),"jk-shot-chimney-A%u-R%02u-T%02u.rgb565",arm,id,tick);
                    shot=capture233(path);if(mismatch)++differences;
                }
                const char* status=!hash?"hash_failed":screen!=displayed?"display_room_mismatch":arm&&want!=perfMode212?"hybrid_fallback":mismatch?"pixel_mismatch":"review_required";
                reportIo.print(f,"%u,%d,%d,%d,%u,%u,%d,%d,%d,%d,%d,%d,%u,%08x,%08x,%u,%s\n",arm,start,seed,direction,charge,tick,screen,displayed,p.x,p.y,p.vx,p.vy,perfMode212,unsigned(hash),unsigned(expected),unsigned(shot),status);
            }
        }
    }
    invalidate233();clutRoom231.closeRoom();scroll19.clear();c.rooms.clear();
    perfMode212=oldMode;focus253=oldFocus;diag222=oldDiag;dmaUpload284=oldDma;gameSettings=oldCfg;
    reportIo.close(f);mark222("chimney_audit",cancel253()?"cancelled":"returned_review_required");
}
#endif


#if JK_DEV_TOOLS
// A/B probes identify the responsible layer, not its original PC depth.
static void runObjectDepthAudit(RuntimeAssets& c, CampaignMusic& music){
    using namespace platformer;
    FILE* f=reportIo.open("jk-diag-object-depth.csv","w");if(!f)return;
    reportIo.print(f,"kind,screen,instance,type,pose,arm,x,y,object_x,object_y,object_w,object_h,hash,reference,shot,status\n");
    const auto oldCfg=gameSettings;const auto oldMode=perfMode212;
    const bool oldFocus=focus253,oldDiag=diag222,oldDma=dmaUpload284;
    focus253=true;diag222=false;dmaUpload284=false;perfMode212=0;
    gameSettings.fps=false;gameSettings.battery=false;gameSettings.timer=0;gameSettings.parallax=true;
    music.stop();invalidate233();clutRoom231.closeRoom();scroll19.clear();c.rooms.clear();
    const auto& w=c.pack.world;Diagnostics hud{};Dust dust{};
    auto probe=[&](const char* kind,int screen,int id,int type,int pose,int ox,int oy,int ow,int oh,const Player& p,const uint16_t* page,const uint16_t* front){
        AnimationPlayer a{};a.advance(p,c.pack,p.x,false,false);a.sceneTick=60;session09::Stats st{};
        uint32_t ref=0;
        for(unsigned arm=0;arm<4&&!cancel253();++arm){
            if(arm==1&&id<0)continue;
            auditPropBehind=arm==1?id:-1;auditHideScrollFront=arm==3;
            const auto* fg=arm==2?nullptr:front;
            draw(scenePose(p),c.pack,page,fg,a,dust,nullptr,false,false,true,hud,fg!=nullptr,music,st,false,false);
            sceDisplayWaitVblankStart();sceGuSwapBuffers();sceDisplayWaitVblankStart();
            const uint32_t hash=frameHash212();if(!arm)ref=hash;
            char path[100];std::snprintf(path,sizeof(path),"jk-shot-depth-%s-S%02d-I%03d-P%02d-A%u.rgb565",kind,screen,id+1,pose,arm);
            const bool shot=capture233(path);
            reportIo.print(f,"%s,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%08x,%08x,%u,%s\n",kind,screen,id,type,pose,arm,p.x/unit,p.y/unit-(43-screen)*roomHeight,ox,oy,ow,oh,unsigned(hash),unsigned(ref),unsigned(shot),!hash||!shot?"capture_failed":arm&&hash!=ref?"layer_difference_review":"review_required");
        }
        auditPropBehind=-1;auditHideScrollFront=false;
    };
    for(int screen=10;screen<=10&&!cancel253();++screen){
        const int room=43-screen;const uint16_t *pg=nullptr,*fg=nullptr;bool loaded=false;
        if(!c.rooms.acquire(c.pack,room,pg,fg,loaded)||!pg){reportIo.print(f,"room,%d,-1,-1,0,0,0,0,0,0,0,0,0,0,0,blocked_room\n",screen);continue;}
        scroll19.acquire(screen);
        // Exhaust every imported animated decoration, irrespective of its name.
        if(hasProps14)for(unsigned i=0;i<props14.instances&&!cancel253();++i){
            const auto& n=props14.item[i];if(n.screen!=screen)continue;
            const auto& t=props14.type[n.type];Player best{};int score=1000000;
            const int bw=width253(w)/unit,bh=height253(w)/unit;
            const int cx=n.x+t.w/2-bw/2,cy=n.y+t.h/2-bh/2;
            for(int y=std::max(0,int(n.y)-bh+1);y<std::min(roomHeight,int(n.y)+int(t.h));++y)
            for(int x=std::max(0,int(n.x)-bw+1);x<std::min(roomWidth-bw+1,int(n.x)+int(t.w));++x){
                const int d=std::abs(x-cx)+std::abs(y-cy);if(d>=score)continue;
                Player p{};p.x=x*unit;p.y=(room*roomHeight+y)*unit;
                if(roomOf(p)!=room||!validBody(w,p))continue;
                best=p;score=d;
            }
            if(score==1000000){reportIo.print(f,"prop,%d,%u,%u,0,0,0,0,%d,%d,%u,%u,0,0,0,blocked_no_overlap_pose\n",screen,i,unsigned(n.type),int(n.x),int(n.y),unsigned(t.w),unsigned(t.h));continue;}
            probe("prop",screen,int(i),int(n.type),0,n.x,n.y,t.w,t.h,best,pg,fg);
        }
        // S10 chimney: 25 spatial cells with valid airborne or supported poses.
        // Also sample the remaining 42 rooms in a 3x3 grid for static foreground.
        const int grid=screen==10?5:3;
        for(int i=0;i<grid*grid&&!cancel253();++i){
            const int tx=(2*(i%grid)+1)*roomWidth/(2*grid),ty=(2*(i/grid)+1)*roomHeight/(2*grid);
            const int dx=roomWidth/(2*grid),dy=roomHeight/(2*grid);
            Player p{};bool found=dev255::supported(w,screen,tx,ty,p,[&](int x,int y){return x>=tx-dx&&x<tx+dx&&y>=ty-dy&&y<ty+dy;});
            if(!found){int score=1000000;for(int y=std::max(0,ty-dy);y<std::min(roomHeight,ty+dy);++y)for(int x=std::max(0,tx-dx);x<std::min(roomWidth,tx+dx);++x){
                const int d=std::abs(x-tx)+std::abs(y-ty);if(d>=score)continue;Player q{};q.x=x*unit;q.y=(room*roomHeight+y)*unit;if(roomOf(q)!=room||!validBody(w,q))continue;p=q;found=true;score=d;
            }}
            if(!found){reportIo.print(f,"grid,%d,-1,-1,%d,0,0,0,0,0,0,0,0,0,0,blocked_no_pose\n",screen,i);continue;}
            probe("grid",screen,-1,-1,i,0,0,0,0,p,pg,fg);
        }
    }
    auditPropBehind=-1;auditHideScrollFront=false;gameSettings=oldCfg;perfMode212=oldMode;focus253=oldFocus;diag222=oldDiag;dmaUpload284=oldDma;
    invalidate233();scroll19.clear();c.rooms.clear();reportIo.close(f);
}
#endif
