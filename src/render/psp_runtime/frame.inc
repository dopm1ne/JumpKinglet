// Private implementation fragment. Included once inside psp_main.cpp's anonymous namespace.
// Keep include order; shared state has translation-unit lifetime.
// HUD, ending composition and frame submission.

void drawDiagnostics(const Diagnostics& diagnostics, bool front) {
    const auto& stats = diagnostics.summary;
    gu::rectangle(58, 4, 364, 61, 0xff211d2c);
    char row[96];
    std::snprintf(row, sizeof(row), "FPS %u.%02u  P50 %u  P95 %u  P99 %u  MAX %u",
                  stats.fps100 / 100, stats.fps100 % 100, stats.p50, stats.p95, stats.p99, stats.max);
    uiLabel(row,7,1,240,false,350);
    std::snprintf(row, sizeof(row), tr("US CPU %u GE %u VB %u  MISSED %u", "US CPU %u GE %u VB %u  PERDIDOS %u"),
                  stats.cpu, stats.ge, stats.present, stats.missed);
    uiLabel(row,17,1,240,false,350);
    std::snprintf(row, sizeof(row), tr("US ROOM %u CAMPAIGN %u  GU B %u", "US SALA %u CAMPAÑA %u  GU B %u"),
                  diagnostics.roomLoad, diagnostics.campaignLoad, stats.commandMax);
    uiLabel(row,27,1,240,false,350);
    std::snprintf(row, sizeof(row), tr("RAM %uK BLOCK %uK CPU %uMHZ", "RAM %uK BLOQUE %uK CPU %uMHZ"), diagnostics.freeKiB,
                  diagnostics.largestKiB,diagnostics.cpuMHz);
    uiLabel(row,37,1,240,false,350);
    (void)front;
    std::snprintf(row, sizeof(row), tr("CACHE %uK HIT %u MISS %u PRE %u", "CACHÉ %uK ACIERTOS %u FALLOS %u PRE %u"),cacheRooms13*768,diagnostics.cacheHits,diagnostics.cacheMisses,diagnostics.prefetches);
    uiLabel(row,47,1,240,false,350);
}

static credit_render::Layout endingCreditsLayout;
static void drawEndingCredits(unsigned tick) {
    const auto fallback = [](const char* text, int y, int anchor, int limit, bool heading, unsigned alpha) {
        panelText202(text, y, anchor, limit, heading ? Font201::Menu : Font201::Small,
                     Align201::Center, 0xffffff, alpha);
    };
    psp_credits::draw(tick, creditBatch262, uiFonts201, endingCreditsLayout, {uiBegin, uiEnd, fallback});
}
static void drawEnding232(const session09::Stats& stats){
    if(!ending232.active)return;
    sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_ALPHA_TEST);sceGuScissor(0,0,480,272);
    const unsigned bars=ending232.bars();if(bars){gu::rectangle(0,0,480,bars,0xff000000);gu::rectangle(0,272-bars,480,bars,0xff000000);}
    if (ending232.observed) drawEndingCredits(ending232.referenceTick());
    const unsigned fade=ending232.observed?std::max(ending232.fade(),credits261::black(ending232.referenceTick())):ending232.fade();if(fade){sceGuEnable(GU_BLEND);sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);gu::rectangle(0,0,480,272,fade<<24);sceGuDisable(GU_BLEND);}
    if(!endingArt240&&ending232.age>=45&&ending232.age<180)panelText202(tr("YOU REACHED THE SUMMIT","LLEGASTE A LA CIMA"),30,240,440,Font201::Menu,Align201::Center,0xffffff,std::min(255u,(ending232.age-45)*255/30));
    if(ending232.age>=ending232.endFlight()+120){panelText202(tr("THE END","FIN"),36,240,440,Font201::Menu,Align201::Center,0xffffff);
        panelText202(tr("Congratulations, Jump King!","¡Felicidades, Jump King!"),70,240,440,Font201::Menu,Align201::Center);
        char line[80];unsigned sec=stats.ticks/60;std::snprintf(line,sizeof(line),tr("Time: %uh %02um %02us","Tiempo: %uh %02um %02us"),sec/3600,sec/60%60,sec%60);panelText202(line,113,240,440,Font201::Menu,Align201::Center);
        std::snprintf(line,sizeof(line),tr("Jumps: %u   Falls: %u","Saltos: %u   Caidas: %u"),unsigned(stats.jumps),unsigned(stats.falls));panelText202(line,137,240,440,Font201::Menu,Align201::Center);
        panelText202("JumpKinglet  /  Nexile",174,240,440,Font201::Menu,Align201::Center,0x999999);
        panelText202(ui202::authorCredit(),193,240,440,Font201::Small,Align201::Center,0x999999);
        if(ending232.summary())panelText202(victorySaveError240?tr("SAVE FAILED - CROSS TO RETRY","ERROR DE GUARDADO - CRUZ REINTENTAR"):tr("START / CROSS - MAIN MENU","START / CRUZ - MENU PRINCIPAL"),220,240,440,Font201::Menu,Align201::Center);}
}

struct DrawTimes {
    SceInt64 geEnd = 0;
    unsigned int cpu = 0, ge = 0, commandBytes = 0;
};

DrawTimes draw(const psp_viewport::ScenePose& pose, const assets::Pack& pack,
          const std::uint16_t* page, const std::uint16_t* front,
          const AnimationPlayer& animation, const Dust& dust, const assets::Npc* npc,
          bool menu, bool error, bool reload, const Diagnostics& diagnostics, bool hasForeground, const CampaignMusic& music, const session09::Stats& stats, bool noclip, bool showStats) {
    using namespace platformer;
    const auto& player = pose.player;
    const int room = pose.room;
    const bool collecting = (diagnostics.enabled || hardware16.active || perfBench212 || endingTiming260) && !menu && !npc;
    const bool observedDraw=!menu&&page&&ending232.active&&ending232.observed&&observedEndingReady259()&&room==0;
    endingWearDraws291[0]=endingWearDraws291[1]=0;
    const auto start = collecting ? sceKernelGetSystemTimeWide() : 0;
    const bool useEndingVram=observedDraw&&endingVramEnabled&&vram212.available();
    if(vram212.key()==render_cache::VramPages::endingKey&&!useEndingVram)vram212.invalidate();
    if(useEndingVram&&(!blackSkip266||credits261::black(ending232.referenceTick())<255u)){
        if(vram212.key()!=render_cache::VramPages::endingKey)invalidate233();
        vram212.prepare(render_cache::VramPages::endingKey,reload,liveSky259->background,liveSky259->midground,front,0,0,uploadEnding91);
    }
    const auto* scroll=scroll19.pixels();
    // Raw room pages and indexed textures share VRAM slots 0 and 1.
    // A non-parallax room can overwrite both slots without changing the
    // optimization mask. Retire the indexed owner BEFORE publishing raw
    // pages, even when its RAM sidecar remains cached in the stream.
    if(page&&!observedDraw&&clutKey233.screen!=-1&&
       (!scroll||clutKey233.pixels!=scroll||clutKey233.mode!=perfMode212||
        clutKey233.screen!=43-room)){
        invalidate233();
    }
    if(page&&!observedDraw){const bool indexedVram=((perfMode212&perf232::residency)||(dmaUpload284&&(perfMode212&16u)))&&clutRoom231.ready&&scroll;
        empty230.prepare(room,reload,scroll?scroll+parallax19::pageBytes/2:nullptr,front);
        if(perfMode212&4)vram212.prepare(room,reload,
            indexedVram?nullptr:(scroll?scroll:page),indexedVram?nullptr:(scroll?scroll+parallax19::pageBytes/2:nullptr),front,
            (perfMode212&8)?empty230.mask[0]:0,(perfMode212&8)?empty230.mask[1]:0,uploadMeasured212);
        cull232.prepare(room,reload,scroll19.header(),scroll);}
    if(perfBench212)prep230=uint32_t(sceKernelGetSystemTimeWide()-start);
    resetTex232();
    sceGuStart(GU_DIRECT, list);
    sceGuDisable(GU_ALPHA_TEST);sceGuDisable(GU_BLEND);
    sceGuScissor(0,0,480,screenHeight);
    // Opaque 5650 background plus explicit black sidebars cover the entire framebuffer.
    if(!(perfMode212&1)||!page){sceGuClearColor(0xff000000);sceGuClear(GU_COLOR_BUFFER_BIT);}
    const auto sceneStart230=perfBench212?sceKernelGetSystemTimeWide():0;
    if(observedDraw){
        if(blackSkip266&&credits261::black(ending232.referenceTick())==255u){
            // The existing final fade covers every scene pixel; do not submit
            // its hidden layers. Explicit clear also works in no-clear mode 1.
            sceGuClearColor(0xff000000);sceGuClear(GU_COLOR_BUFFER_BIT);
        }else drawObservedScene259(page,front,liveActor259,liveSky259,ending232.referenceTick(),useEndingVram,
                outfit251::observedWearMask(stats,gameSettings.disabledOutfits));
    }
    if(!observedDraw&&(!menu||page))drawImported(pack,page,front,pose,animation,reload,stats.inventory,stats.awards);
    if(perfBench212)scene230=uint32_t(sceKernelGetSystemTimeWide()-sceneStart230);
    gu::rectangle(0,0,screenLeft,screenHeight,0xff000000);
    gu::rectangle(screenLeft+roomScreenWidth,0,480-screenLeft-roomScreenWidth,screenHeight,0xff000000);
    if (menu) {
        drawMenu(error, diagnostics.enabled,stats,pack);
    } else {
        sceGuScissor(screenLeft, 0, roomScreenWidth, screenHeight);
        if(!observedDraw)psp_effects::drawDust(dust,room,{hasParticles10?particles10:nullptr,texture,extraFlush212});
        sceGuScissor(0, 0, 480, screenHeight);
        if (npc) {
            // Legacy campaign fallback follows the panel-free private dialogue style.
            for (int i = 0; i < npc->lines; ++i)
                panelText202(npc->text[i], 194 + i * 12, 240, roomScreenWidth-16,
                             Font201::Dialogue,Align201::Center);
        }
        if (!observedDraw && !showStats && !noclip) drawDialogue20();
    }

    if (!menu && !npc) {
        if (!diagnostics.enabled && !showStats && (!diag222 || hudPreview252) && !perfBench212 && !ending232.active) {
            const int progress=ui20::progress(gameSettings.progress,pack.spawn.y,player.y,
                                              pack.world.roomCount,room);
            if (progress>=0) {
                psp_text::drawIndicator(uiFonts201,textDrawOps,hud252::Indicator::Progress,progress);
            }
        }
        if(gameSettings.fps && (!diag222 || hudPreview252) && !perfBench212 && !diagnostics.enabled && !showStats && !ending232.active){
            psp_text::drawIndicator(uiFonts201,textDrawOps,hud252::Indicator::Fps,
                                    int(std::min(fps252.tenth,9995u)));
        }
        if(gameSettings.timer && !diagnostics.enabled && !showStats && (!diag222||hudPreview252) && !perfBench212 && !ending232.active && !noclip && !practice13.active){
            psp_text::drawTimer(uiFonts201, textDrawOps, stats.ticks, gameSettings.timer == 2);
        }
        const int screen=43-room;
        const bool speechVisible=npcData20 && conversation20.active>=0;
        if (const char* name=location11.textAt(screen); name && !ending232.active && !noclip && !showStats &&
            !speechVisible && pack.world.roomCount==43)
            drawLocationLabel(name);
    }
    if (!menu && practice13.active) uiLabel(replay13.recording?tr("PRACTICE REC", "Grabando práctica"):replay13.playing?tr("REPLAY", "Repetición"):tr("PRACTICE", "Práctica"),221,1,screenLeft+10,true);
    if((!menu||menu13.page==experience13::Menu::Pause)&&gameSettings.battery&&batteryPercent>=0){
        psp_text::drawIndicator(uiFonts201,textDrawOps,hud252::Indicator::Battery,batteryPercent,
                                batteryPercent<=20?hud252::lowBatteryRgb:hud252::indicatorRgb);
    }
    // A low battery changes only the percentage color, never the playfield.
    if(!menu&&saveError10)uiLabel(tr("AUTOSAVE ERROR", "Error de autoguardado"),205,1);
    if (!menu && noclip) uiLabel(tr("NOCLIP", "Sin colisión"), 244, 1);
    if (!menu && trace10.active) uiLabel(trace10.truncated?tr("REC FULL", "REC lleno"):tr("REC", "Grabando"), 232, 1);
    else if (!menu && trace10.status) uiLabel(trace10.status==1?tr("CSV OK", "CSV guardado"):trace10.status==3?tr("CSV PARTIAL", "CSV parcial"):tr("CSV ERR", "Error de CSV"), 232, 1);
    if (showStats && !menu) {
        gu::rectangle(90,65,300,139,0xff171717);
        char line[48];
        std::snprintf(line,sizeof(line),tr("TIME %u S", "Tiempo: %u s"),unsigned(stats.ticks/60)); uiLabel(line,75,1);
        std::snprintf(line,sizeof(line),tr("JUMPS %u", "Saltos: %u"),unsigned(stats.jumps)); uiLabel(line,91,1);
        std::snprintf(line,sizeof(line),tr("HARD FALLS %u", "Caídas fuertes: %u"),unsigned(stats.falls)); uiLabel(line,107,1);
        std::snprintf(line,sizeof(line),tr("BEST %u%%", "Altura máxima: %u%%"),unsigned(stats.best)); uiLabel(line,123,1);
        std::snprintf(line,sizeof(line),practice13.active?tr("PRACTICE - NO AWARDS", "Práctica - sin logros"):tr("AWARDS %u/3", "Logros %u/3"),unsigned(bool(stats.awards&1)+bool(stats.awards&2)+bool(stats.awards&4))); uiLabel(line,139,1);
        uiLabel(stats.inventory&1?tr("CAP: COLLECTED", "Gorra: recogida"):tr("CAP: NOT FOUND", "Gorra: sin recoger"),155,1);
        if (npcData20) {
            const char* trade = (stats.awards & dialogue20::shoes) ? tr("SHOES: ACQUIRED", "Zapatos: adquiridos")
                : (stats.awards & dialogue20::goldRing) ? tr("GOLD RING: COLLECTED", "Anillo de oro: recogido") : tr("GOLD RING: NOT FOUND", "Anillo de oro: sin recoger");
            uiLabel(trade,170,1);
        }
        uiLabel(tr("TRIANGLE CLOSE", "Triángulo: cerrar"),185,1);
    }
    if (diagnostics.enabled && collecting && diagnostics.ready) {
        drawDiagnostics(diagnostics, hasForeground);
    } else if (diagnostics.enabled && !menu) {
        gu::rectangle(118, 5, 244, 15, 0xff211d2c);
        uiLabel(collecting ? tr("HUD active - measuring", "HUD activo - midiendo") : tr("HUD active - paused", "HUD activo - en pausa"), 9, 1);
    }
    if (diagnostics.enabled && !menu) {
        char tickStatus[80];std::snprintf(tickStatus,sizeof(tickStatus),tr("SIM DROP %u TERRAIN %s", "Pasos omitidos %u - terreno %s"),diagnostics.droppedTicks,pack.world.terrain12?tr("ON", "sí"):tr("OFF", "no"));uiLabel(tickStatus, 238, 1);
        char musicStatus[80];
        music.describe(musicStatus, sizeof(musicStatus), gameSettings.spanish);
        gu::rectangle(47,250,386,22,0xff211d2c);
        uiLabel(hasSfx10 ? tr("SFX OK","Efectos disponibles") : tr("SFX missing","Efectos no disponibles"),250,1,57,true);
        uiLabel(musicStatus,259,1);
    }
    if(!menu&&hardware16.active)uiLabel(tr("HW REC", "Grabando métricas"),221,1,387);
    else if(hardware16.status && (!menu||menu13.page!=experience13::Menu::Intro))uiLabel(hardware16.status==1?tr("HW CSV OK", "Métricas guardadas"):tr("HW CSV ERR", "Error de métricas"),menu?0:221,1,menu?100:387);
    if(!menu && noclip && flightBlocked17 && !saveError10)uiLabel(tr("MOVE TO FREE SPACE", "Muévete a una zona libre"),205,1);
    
    if(perfBench212){char b[16];std::snprintf(b,sizeof(b),"%u%%",focus253?70+perfPercent212*29/100:diag222?perfPercent212*80/100:perfPercent212);uiLabel("RENDER",8,1,screenLeft/2,false,screenLeft-4);uiLabel(b,22,1,screenLeft/2,false,screenLeft-4);std::snprintf(b,sizeof(b),"S%u M%u",perfScreen212,perfMode212);uiLabel(b,36,1,screenLeft/2,false,screenLeft-4);if(perfPercent212>0){unsigned sec=unsigned((sceKernelGetSystemTimeWide()-perfStart221)/1000000);const unsigned eta=std::min(5999u,unsigned(uint64_t(sec)*(100-perfPercent212)/perfPercent212));uiLabel("EST",50,1,screenLeft/2,false,screenLeft-4);std::snprintf(b,sizeof(b),"%02u:%02u",eta/60,eta%60);uiLabel(b,64,1,screenLeft/2,false,screenLeft-4);}}
    else if(perfBenchStatus212&&!menu&&!hudPreview252&&!ending232.active)uiLabel(perfBenchStatus212==1?"BENCH 100% CSV OK":perfBenchStatus212==2?"BENCH STOPPED":"BENCH CSV ERR",205,1);
    drawEnding232(stats);
#if JK_DEV_TOOLS
    if(dev.enabled&&!menu&&!perfBench212&&!ending232.active){
        const auto& w=pack.world;const auto& p=devPlayer;const int room=roomOf(p);
        auto outline=[](int x,int y,int ww,int hh,unsigned c){if(ww<2||hh<2)return;sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_BLEND);sceGuDisable(GU_ALPHA_TEST);gu::rectangle(x,y,ww,1,c);gu::rectangle(x,y+hh-1,ww,1,c);gu::rectangle(x,y,1,hh,c);gu::rectangle(x+ww-1,y,1,hh,c);};
        if(dev.terrain&&w.terrain12&&room>=0&&room<w.roomCount){
            sceGuScissor(screenLeft,0,roomScreenWidth,screenHeight);
            const int cx=p.x/unit/tilePixels,cy=(p.y/unit-room*roomHeight)/tilePixels;
            // Bounded local overlay (7 x 7 tiles), not a full-map GU list.
            for(int y=std::max(0,cy-3);y<=std::min(roomRows-1,cy+3);++y)for(int x=std::max(0,cx-3);x<=std::min(roomColumns-1,cx+3);++x){
                unsigned c=0;const auto row=room*roomRows+y;const uint64_t bit=uint64_t(1)<<x;const auto& t=w.terrain12->rows;
                if(t[Terrain12::Solid][row]&bit)c=0xff4444ff;
                if((t[Terrain12::FloorRise][row]|t[Terrain12::FloorFall][row]|t[Terrain12::RoofRise][row]|t[Terrain12::RoofFall][row])&bit)c=0xff00dfff;
                if(t[Terrain12::Ice][row]&bit)c=0xffffd040;
                if((t[Terrain12::Snow][row]|t[Terrain12::ThinSnow][row])&bit)c=0xffffffff;
                if(c)outline(screenLeft+screenPixels(x*tilePixels*unit),screenPixels(y*tilePixels*unit),screenPixels(tilePixels*unit),screenPixels(tilePixels*unit),c);
            }
            sceGuScissor(0,0,480,screenHeight);
        }
        if(dev.hitbox){int x=screenLeft+screenPixels(p.x),y=screenPixels(p.y-room*roomHeight*unit);outline(x,y,screenPixels(width253(w)),screenPixels(height253(w)),0xff00ff00);}
        if(dev.hud&&!dev.open){char b[96];std::snprintf(b,sizeof(b),"DEV S%02d  X%d Y%d  VX%d VY%d Q8",dev255::screen(w,p),p.x/unit,(p.y/unit-room*roomHeight),p.vx,p.vy);uiLabel(b,2,1,240,false,roomScreenWidth-8);std::snprintf(b,sizeof(b),"C%d R%d G%d W%d %s",p.charge,p.recovery,int(p.grounded),int(p.windLatch254),dev.frozen?"FROZEN: R STEP":"L+SELECT: DEV");uiLabel(b,14,1,240,false,roomScreenWidth-8);}
        if(dev.open){sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_ALPHA_TEST);sceGuDisable(GU_BLEND);gu::rectangle(80,24,320,224,0xff181818);uiLabel("DEVELOPER - TEST SAVE",32,1);const int first=std::clamp(dev.selected-3,0,dev255::count-8);
            for(int i=first;i<first+8;++i){char b[96];char value[24]{};switch(i){case 0:std::snprintf(value,sizeof(value)," [%02d]",dev.target);break;case 1:std::snprintf(value,sizeof(value)," [%s]",noclip?"ON":"OFF");break;case 2:std::snprintf(value,sizeof(value)," [%d px]",dev.dropHeight);break;case 3:std::snprintf(value,sizeof(value)," [%s]",dev.hitbox?"ON":"OFF");break;case 4:std::snprintf(value,sizeof(value)," [%s]",dev.terrain?"ON":"OFF");break;case 5:std::snprintf(value,sizeof(value)," [%s]",dev.hud?"ON":"OFF");break;case 6:std::snprintf(value,sizeof(value)," [%s]",dev.frozen?"ON":"OFF");break;case 7:if(npcData20)std::snprintf(value,sizeof(value)," [%d / S%02u]",dev.npc+1,unsigned(npcData20->npcs[dev.npc].screen));else std::snprintf(value,sizeof(value)," [%d]",dev.npc+1);break;case 8:std::snprintf(value,sizeof(value)," [%d]",dev.progress);break;case 9:std::snprintf(value,sizeof(value)," [%d]",dev.raven);break;default:break;}std::snprintf(b,sizeof(b),"%s%s%s",i==dev.selected?"> ":"  ",dev255::labels[i],value);uiLabel(b,54+(i-first)*19,1,91,true,298);}
            uiLabel(dev.status,213,1,240,false,302);uiLabel("UP/DOWN  LEFT/RIGHT  X APPLY  O BACK",230,1,240,false,308);
        }
    }
#endif
    const auto bytes = sceGuFinish();
    const auto submitted = collecting ? sceKernelGetSystemTimeWide() : 0;
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    if (!collecting)
        return {};
    const auto geEnd = sceKernelGetSystemTimeWide();
    return {static_cast<SceInt64>(geEnd), static_cast<unsigned int>(submitted - start),
            static_cast<unsigned int>(geEnd - submitted), static_cast<unsigned int>(bytes)};
}

