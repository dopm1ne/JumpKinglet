static bool cancel253(){sceKernelCheckCallback();SceCtrlData p{};sceCtrlPeekBufferPositive(&p,1);return exitRequested||powerEvents13.load()!=0||bool(p.Buttons&PSP_CTRL_CIRCLE);}
static void progress253(unsigned n,unsigned total){progress222("PHYSICS REPLAY",5+60*n/total,n,total);}
static bool runFocused253(RuntimeAssets& c,int campaign,const CampaignMusic& music,bool foreground,const session09::Stats& stats,bool render=true){
    if(!c.pack.world.terrain12||c.pack.world.roomCount!=43){mark222("reference253","blocked_terrain");return false;}
    diagnostic::ReferenceAuditContext ctx{c.pack.world,terrain12,referenceTerrain253,referenceTerrainReady253,reportIo,cancel253,progress253,mark222};
    const bool ok=diagnostic::runReferenceAudit(ctx);
    if(!ok||cancel253())return false;
    if(render){progress222("TARGETED RENDER",70);focus253=true;runPerf212(c,campaign,music,foreground,stats);focus253=false;}
    return !render||perfBenchStatus212==1;
}

static void runAudit256(RuntimeAssets& c){
    using namespace platformer;
    if(!referenceTerrainReady253){mark222("audit256","blocked_reference_not_ready");return;}
    auto w=c.pack.world;w.parity253=true;w.controlProfile11=true;w.slopeFidelity022=true;w.terrain12=&referenceTerrain253;w.rows=referenceTerrain253.rows[0].data();
    Player seed=c.pack.spawn;seed.x-=unit;seed.y-=2*unit;
    FILE* f=reportIo.open("jk-diag256-audit.csv","w");if(!f)return;reportIo.print(f,"case,status,detail\n");
    auto row=[&](const char* a,const char* b,const char* d){reportIo.print(f,"%s,%s,%s\n",a,b,d);reportIo.flush(f);};
    FILE* trace=reportIo.open("jk-diag256-falls.csv","w");if(trace){reportIo.print(trace,"case,tick,screen,x_q8,y_q8,vx_q8,vy_q8,ground,recovery,animation,frame,sprite,valid\n");
        for(int screen:{1,13,25,29,37,43})for(int height:{12,32,64,96,128}){if(cancel253())break;Player p{};char name[48];std::snprintf(name,sizeof(name),"fall_S%d_H%d",screen,height);
            bool fallback=false;
            if(!dev255::supported(w,screen,240,260,p)||!dev255::drop(w,p,height)){
                const auto safeAbove=[&](int x,int y){
                    auto candidate=dev255::resetAt(x*unit,((w.roomCount-screen)*roomHeight+y)*unit,true);
                    return dev255::drop(w,candidate,height);
                };
                if(!dev255::supported(w,screen,240,260,p,safeAbove)||!dev255::drop(w,p,height)){
                    row(name,"blocked","no safe injected start after alternate support search");continue;
                }
                fallback=true;
            }AnimationPlayer a{};bool valid=true,landed=false;
            for(unsigned t=0;t<480&&!cancel253();++t){const auto prev=p;w.tick12=t;step(p,{false,t>=360,false},w);a.advance(p,c.pack,prev.x,!prev.grounded&&p.grounded,!prev.grounded&&!p.grounded&&prev.vx&&p.vx&&((prev.vx<0)!=(p.vx<0)));valid=validBody(w,p);landed|=p.grounded;reportIo.print(trace,"%s,%u,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%d\n",name,t,dev255::screen(w,p),p.x,p.y,p.vx,p.vy,int(p.grounded),p.recovery,unsigned(a.state),a.frame,animation18::selected(c.pack,p,a,true,true),int(valid));if(!valid)break;}
            row(name,!valid?"invalid_body":cancel253()?"cancelled":landed?"observed":"partial",fallback?"alternate safe support; synthetic candidate trajectory":"candidate long trajectory; not PC equivalence");}
        reportIo.close(trace);}else row("long_falls","error","cannot write trace");
    if(!cancel253()&&validBody(w,seed)){
        // Unique artificial campaign ID in diagnostic installation. Never target real profile.
        const int key=25600000+int(sceKernelGetSystemTimeWide()%1000000);session10::Store a;Player p=seed;session09::Stats st{};
        bool clean=!a.load(key,w,seed,p,st,2)&&!a.blocked;bool ok=clean;
        if(ok){st.ticks=10;ok=a.save(w,seed,st);st.ticks=20;ok=ok&&a.save(w,seed,st);}
        char path[96];if(ok){a.path(path,sizeof(path),a.slot);FILE* bad=reportIo.open(path,"wb");if(bad){bool wrote=std::fwrite("bad",1,3,bad)==3;bool closed=reportIo.close(bad)==0;ok=wrote&&closed;}else ok=false;}
        session10::Store b;session09::Stats restored{};p=seed;bool recovery=ok&&b.load(key,w,seed,p,restored,2)&&b.recovered&&restored.ticks==10;
        row("save_truncated_latest",recovery?"pass":"fail","previous valid slot must survive");
        if(recovery){b.path(path,sizeof(path),b.slot);FILE* bad=reportIo.open(path,"wb");bool wrote=false;if(bad){wrote=std::fwrite("bad",1,3,bad)==3;wrote=(reportIo.close(bad)==0)&&wrote;}session10::Store blocked;bool denied=wrote&&!blocked.load(key,w,seed,p,restored,2)&&blocked.blocked&&!blocked.save(w,seed,st);row("save_both_corrupt",denied?"pass":"fail","do not overwrite both corrupt slots");}
        else row("save_both_corrupt","blocked","first recovery failed");
        session10::Store v;session09::Stats done{};p=seed;bool fresh=!v.load(key+1000000,w,seed,p,done,2)&&!v.blocked;content240::complete(done);bool written=fresh&&v.save(w,seed,done)&&v.save(w,seed,done);session10::Store reload;session09::Stats loaded{};bool closed=written&&reload.load(key+1000000,w,seed,p,loaded,2)&&!polish256::resumable(true,loaded)&&content240::verifiedVictory(reload,loaded);row("victory_reload_closed",closed?"pass":"fail","persisted victory cannot continue; menu integration manual");
    }else row("save_faults","blocked","invalid candidate seed or cancellation");
    controls11::LocationIntro l;l.notifyKnown=true;l.tick(2,false);bool air=!l.text();l.tick(2,true);bool discovery=l.text()&&!l.small;l.tick(6,true);bool next=l.text()&&!l.small&&l.titleScreen()==6;l.tick(4,true);bool known=l.small&&l.titleScreen()==2;l={};l.notifyKnown=true;l.highestUnlock=15;l.tick(17,true);bool resume=l.small&&l.titleScreen()==15;row("locations",air&&discovery&&next&&known&&resume?"pass":"fail","airborne discovery blocked; known return and resume; zone range approximated");
    if(npcData20&&!cancel253()){FILE* n=reportIo.open("jk-diag256-npc-progress.csv","w");if(n){reportIo.print(n,"npc,progress,equipment,quote,active,ticks,status\n");for(unsigned i=0;i<dialogue20::npcCount;++i)for(unsigned progress:{0u,9u,15u,30u,43u})for(unsigned gear:{0u,unsigned(dialogue20::goldRing),unsigned(dialogue20::shoes),unsigned(dialogue20::completed)}){const auto& npc=npcData20->npcs[i];dialogue20::Conversation talk{};uint32_t flags=(progress<<16)|gear;unsigned t=0;for(;t<std::min(10000u,unsigned(npc.delay)+2)&&talk.active<0&&!cancel253();++t)talk.tick(*npcData20,npc.screen,npc.triggerX,npc.triggerY,18,26,flags,1234+t);reportIo.print(n,"%u,%u,%u,%d,%d,%u,%s\n",i,progress,gear,talk.quote,talk.active,t,talk.active>=0?"observed":"no_quote_or_blocked");}reportIo.close(n);}}
    // Exercise trigger boundaries and delays using the real imported NPC metadata.
    if(npcData20&&!cancel253()){
        FILE* n=reportIo.open("jk-diag257-npc-boundaries.csv","w");
        if(n){
            reportIo.print(n,"npc,edge_left,edge_right,edge_top,edge_bottom,inside,delay,exit_reset,classification\n");
            for(unsigned i=0;i<dialogue20::npcCount&&!cancel253();++i){
                const auto& a=npcData20->npcs[i];const int x=a.triggerX,y=a.triggerY;
                constexpr int bw=18,bh=26;
                const bool left=!dialogue20::touches(a,a.screen,x-bw,y,bw,bh);
                const bool right=!dialogue20::touches(a,a.screen,x+a.triggerW,y,bw,bh);
                const bool top=!dialogue20::touches(a,a.screen,x,y-bh,bw,bh);
                const bool bottom=!dialogue20::touches(a,a.screen,x,y+a.triggerH,bw,bh);
                const bool inside=dialogue20::touches(a,a.screen,x,y,bw,bh);
                dialogue20::Conversation talk{};uint32_t flags=43u<<16;bool delay=true;
                for(unsigned t=0;t<unsigned(a.delay);++t){talk.tick(*npcData20,a.screen,x,y,bw,bh,flags,t+1);delay&=talk.active<0;}
                talk.tick(*npcData20,a.screen,x,y,bw,bh,flags,unsigned(a.delay)+1);
                const bool eligible=talk.active==int(i);
                talk.tick(*npcData20,a.screen,x-bw-1,y,bw,bh,flags,0);
                const bool reset=talk.active<0&&talk.quote<0;
                const bool geometry=left&&right&&top&&bottom&&inside&&delay&&reset;
                reportIo.print(n,"%u,%d,%d,%d,%d,%d,%d,%d,%s\n",i,int(left),int(right),int(top),int(bottom),int(inside),int(delay),int(reset),!geometry?"fail":eligible?"synthetic_pass":"quote_or_overlap_blocked");
            }
            reportIo.close(n);
        }
    }
    row("legacy_extras","observed","following audio and presentation diagnostics include old physics traces; candidate falls are separate");
    reportIo.close(f);
}

// Diagnostic-only entry point: all positions belong to local simulated players.

