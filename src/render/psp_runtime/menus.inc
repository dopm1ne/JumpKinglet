// Private implementation fragment. Included once inside psp_main.cpp's anonymous namespace.
// Keep include order; shared state has translation-unit lifetime.
// Menu composition and legacy interaction helper.

// The panels follow the supplied PC references, reflowed for 480x272.
static void panel202(ui202::Panel p) {
    const auto x=p.x,y=p.y,w=p.w,h=p.h;
    gu::rectangle(x,y,w,h,0xff000000);
    if(hasChrome203&&w>=24&&h>=24){
        const int sx[]={0,16,32,48}, sy[]={0,16,32,48};
        const int dx[]={x,x+12,x+w-12,x+w},dy[]={y,y+12,y+h-12,y+h};
        uiBegin(uiChrome203,64,64);
        for(int j=0;j<3;++j)for(int i=0;i<3;++i)if(i!=1||j!=1)
            sprite(sx[i],sy[j],sx[i+1],sy[j+1],dx[i],dy[j],dx[i+1],dy[j+1]);
        uiEnd();return;
    }
    constexpr unsigned edge=0xff7e7e7e;
    gu::rectangle(x+5,y,w-10,1,edge);gu::rectangle(x+5,y+h-1,w-10,1,edge);
    gu::rectangle(x,y+5,1,h-10,edge);gu::rectangle(x+w-1,y+5,1,h-10,edge);
    for(int i=0;i<5;++i){
        gu::rectangle(x+i,y+4-i,1,1,edge);gu::rectangle(x+w-1-i,y+4-i,1,1,edge);
        gu::rectangle(x+i,y+h-5+i,1,1,edge);gu::rectangle(x+w-1-i,y+h-5+i,1,1,edge);
    }
}
static void arrow202(int x,int y,bool active) {
    (void)active;
    if(hasChrome203){uiBegin(uiChrome203,64,64);sprite(48,0,64,14,x-2,y-3,x+10,y+8);uiEnd();return;}
    constexpr unsigned white=0xffffffff;
    gu::rectangle(x,y+3,9,1,white);
    for(int i=0;i<4;++i){gu::rectangle(x+i,y+i,2,1,white);gu::rectangle(x+i,y+6-i,2,1,white);}
}
// Credit typography only: retain the original prefix face and use the
// regular Pixolde (Dialogue atlas) for the lowercase encoded name.
static void drawAuthorCredit(int y,int anchor,int limit,Align201 align,unsigned rgb,unsigned alpha){
    char32_t glyphs[ui20::pageCapacity]{};
    ui20::decodeLabel(ui202::authorCredit(),glyphs,ui20::pageCapacity);
    const auto prefix=psp_text::authorPrefixFace,name=psp_text::authorNameFace;
    const auto& a=uiFonts201->metrics[unsigned(prefix)];
    const auto& b=uiFonts201->metrics[unsigned(name)];
    constexpr unsigned cut=ui202::authorPrefixLength,n=ui202::authorNameLength;
    const int first=ui20::width(a,glyphs,cut),total=first+ui20::width(b,glyphs+cut,n);
    const auto scale=unsigned(std::clamp(limit*256/std::max(1,total),1,256));
    const int width=ui20::scaled(total,scale),x=anchor-(align==Align201::Center?width/2:align==Align201::Right?width:0);
    const int offset=ui20::scaled(ui20::ink(a,glyphs,cut).bottom-ui20::ink(b,glyphs+cut,n).bottom,scale);
    const psp_text::Ops ops{uiBegin,uiEnd,legacyUiLabel,label};
    psp_text::draw(uiFonts201,ops,glyphs,cut,cut,y,x,prefix,Align201::Left,alpha,rgb,false,scale);
    psp_text::draw(uiFonts201,ops,glyphs+cut,n,n,y+offset,x+ui20::scaled(first,scale),name,Align201::Left,alpha,rgb,false,scale);
}
static void panelText202(const char* text,int y,int anchor,int maxWidth,Font201 font=Font201::Menu,
                         Align201 align=Align201::Left,unsigned rgb=0xffffff,unsigned alpha=255) {
    if(uiFonts201&&text==ui202::authorCredit()){drawAuthorCredit(y,anchor,maxWidth,align,rgb,alpha);return;}
    char32_t glyphs[ui20::pageCapacity];unsigned len=ui20::decodeLabel(text,glyphs,ui20::pageCapacity);
    const auto& metrics=uiFonts201?uiFonts201->metrics[static_cast<unsigned>(font)]:ui20::bitmapMetrics;
    len=ui20::fit(metrics,glyphs,len,maxWidth);
    if(!uiFonts201){
        if(alpha<128)return;
        char fallback[ui20::pageCapacity+1]{};
        for(unsigned i=0;i<len;++i)fallback[i]=ui20::asciiFallback(glyphs[i]);
        label(fallback,y+4,1,0xff000000|rgb,anchor+(align==Align201::Left?int(len)*3:align==Align201::Right?-int(len)*3:0));
    }else drawStyledText(glyphs,len,len,y,anchor,font,align,alpha,rgb);
}
// A single render path for both header credits. Visibility, baseline,
 // font and color cannot drift apart; copyright retains its original anchor.
static void drawHeaderCredits(){
    constexpr int y=ui202::mainCredit.y;
    constexpr unsigned rgb=ui202::headerCreditRgb;
    panelText202(ui202::authorCredit(),y,ui202::mainCredit.x,ui202::mainCredit.w,Font201::Menu,Align201::Left,rgb);
    panelText202(ui202::originalCredit,y,ui202::originalCreditRight,ui202::originalCreditWidth,Font201::Menu,Align201::Right,rgb);
}
static const psp_menu_details::Ops menuDetailOps{panel202,arrow202,panelText202,drawStyledText};
static void rows202(ui202::Panel p,const char* const* rows,int count,int selected,bool active,Font201 font=Font201::Menu,int extra=0,bool adaptive=false) {
    psp_menu_details::rows(p,rows,count,selected,active,font,extra,adaptive,uiFonts201,menuDetailOps);
}
static ui202::Panel pauseChild(const ui202::Panel& parent,int selected,const char* const* rows,int count,int extra=0){
    return psp_menu_details::child(parent,selected,rows,count,extra,uiFonts201);
}
static const char* campaignLabel(const assets::Pack& pack){
    return practice13.active?tr("PRACTICE","PRÁCTICA"):(pack.world.roomCount==43&&controls11::originalSprites(pack)?tr("MAIN BABE","CAMPAÑA PRINCIPAL"):pack.title);
}
static void stats202(ui202::Panel p,const session09::Stats& stats,const assets::Pack& pack){
    psp_menu_details::stats(p,campaignLabel(pack),stats,gameSettings.spanish,menuDetailOps);
}
static void drawTitle273(unsigned alpha,int offset){
    if(!hasTitle||!alpha)return;
    using platformer::unit;
    const int left=screenLeft+screenPixels(44*unit),right=screenLeft+screenPixels(436*unit);
    const int y=105+offset-111/2;
    uiBegin(titleArt,512,128);sceGuColor((alpha<<24)|0xffffff);sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGBA);
    sprite(0,0,392,111,left,screenPixels(y*unit),right,screenPixels((y+111)*unit));sceGuColor(0xffffffff);uiEnd();
}
// All front-end geometry is in original 480x360 logical pixels. Project
// glyph edges, not only anchor positions. Existing atlas and nearest filter
// are reused; no framebuffer, per-frame heap allocation, or font replacement.
static int width278(const char* text,Font201 font){
    char32_t glyphs[ui20::pageCapacity];unsigned n=ui20::decodeLabel(text,glyphs,ui20::pageCapacity);
    return ui202::logicalWidth(ui20::width(uiFonts201?uiFonts201->metrics[unsigned(font)]:ui20::bitmapMetrics,glyphs,n));
}
static void text278(const char* text,int y,int x,int limit,Font201 font=Font201::Menu,Align201 align=Align201::Left,unsigned rgb=0xffffff,unsigned alpha=255){
    char32_t glyphs[ui20::pageCapacity];unsigned n=ui20::decodeLabel(text,glyphs,ui20::pageCapacity);
    // Prefer the original face at native PSP pixel size. Small labels are
    // promoted when space permits; long localized labels use the native
    // smaller face before resorting to the old logical scale.
    const int available=ui202::nativeWidth(limit);
    if(uiFonts201&&text==ui202::authorCredit()){
        drawAuthorCredit(ui202::pc278::scale(y),ui202::pc278::x(x),available,align,rgb,alpha);return;
    }
    auto fits=[&](Font201 f){return ui20::width(uiFonts201?uiFonts201->metrics[unsigned(f)]:ui20::bitmapMetrics,glyphs,n)<=available;};
    Font201 native=font==Font201::Small?Font201::Menu:font;
    if(!fits(native))native=Font201::Title;
    if(!fits(native))native=Font201::Small;
    if(fits(native)){
        drawStyledText(glyphs,n,n,ui202::pc278::scale(y),ui202::pc278::x(x),native,align,alpha,rgb);
    }else{
        n=ui20::fit(uiFonts201?uiFonts201->metrics[unsigned(font)]:ui20::bitmapMetrics,glyphs,n,limit);
        drawStyledText(glyphs,n,n,y,x,font,align,alpha,rgb,true);
    }
}
static void arrow278(int x,int y){
    namespace g=ui202::pc278;
    if(hasChrome203){uiBegin(uiChrome203,64,64);sprite(48,0,64,14,g::x(x),g::scale(y),g::x(x+16),g::scale(y+14));uiEnd();}
    else arrow202(g::x(x+2),g::scale(y+4),true);
}
static void rows278(int x,int y,int minW,int maxW,const char* const* rows,int count,int selected,Font201 font=Font201::Menu){
    namespace g=ui202::pc278;
    int width=minW;
    for(int i=0;i<count;++i)width=std::max(width,width278(rows[i],font)+33);
    width=std::min(width,maxW);
    // Six PSP-specific In-Game rows must leave the original footer visible.
    const int step=y==g::rowsY&&count>5?21:g::rowStep;
    panel202(g::project({x,y,width,21+count*step}));
    for(int i=0;i<count;++i){
        const int yy=y+14+i*step;
        const int dx=i==selected?g::selectedOffset:0;
        if(i==selected)arrow278(x+2,yy+2);
        text278(rows[i],yy,x+g::indent+dx,width-g::indent-dx-7,font);
    }
}
static void frontStats278(const session09::Stats& st){
    namespace g=ui202::pc278;
    const auto p=g::stats;panel202(g::project(p));
    char text[96];const auto sec=st.ticks/60;
    text278(tr("Main Babe","Campaña principal"),191,232,222,Font201::Menu,Align201::Left,0x999999);
    // Original has lifetime attempt/session counters. We do not invent values
    // or alter the existing save format; reserve that row until implemented.
    std::snprintf(text,sizeof(text),tr("Time: %u:%02u:%02u","Tiempo: %u:%02u:%02u"),sec/3600,sec/60%60,sec%60);
    text278(text,241,232,222,Font201::Menu,Align201::Left,0xb0b0b0);
    std::snprintf(text,sizeof(text),tr("Jumps: %u","Saltos: %u"),unsigned(st.jumps));text278(text,266,232,222,Font201::Menu,Align201::Left,0x999999);
    std::snprintf(text,sizeof(text),tr("Falls: %u","Caídas: %u"),unsigned(st.falls));text278(text,291,232,222,Font201::Menu,Align201::Left,0x999999);
}
static bool drawFront278(bool error,const session09::Stats& stats){
    using M=experience13::Menu;namespace g=ui202::pc278;
    const auto page=menu13.page;
    if(menu13.pauseBackdrop())return false;
    if(page!=M::Title&&page!=M::Main&&page!=M::Options&&page!=M::Extras&&page!=M::Graphics&&page!=M::Audio&&page!=M::InGame&&page!=M::Controls&&page!=M::Confirm)return false;
    // Only the original logical game area is used, keeping its 4:3 proportions.
    sceGuScissor(screenLeft,0,roomScreenWidth,screenHeight);
    const bool title=page==M::Title;
    if(page!=M::Controls)drawTitle273(title?hud252::logoAlpha(titleFrames14):255,title?hud252::logoOffset(titleFrames14):0);
    // Use the full widescreen header, not the cropped 4:3 game viewport.
    sceGuScissor(0,0,480,screenHeight);
    if(ui202::headerCreditsVisible(title))drawHeaderCredits();
    sceGuScissor(screenLeft,0,roomScreenWidth,screenHeight);
    if(title){
        if(titleFrames14>=hud252::readyTicks)text278(tr("Press Start","Pulsa Start"),g::promptY,240,440,Font201::Menu,Align201::Center,0xffffff,titlePressed252?hud252::pressAlpha(titlePress252):hud252::idleAlpha(titlePromptTicks211));
        sceGuScissor(0,0,480,screenHeight);
        panelText202(JUMPKINGLET_VERSION,250,475,53,Font201::Small,Align201::Right,0xaaaaaa,190);
        return true;
    }
    const auto labels=menu_ui::labels(gameSettings.spanish,true);
    const auto& main=labels.main;
    const auto& opts=labels.options;
    const auto& extras=labels.extras;
    if(page!=M::Controls)frontStats278(stats);
    const int rootSel=page==M::Main?menu13.selected:page==M::Extras?2:page==M::Confirm?(menu13.quitConfirm278?4:1):3;
    if(page!=M::Controls)rows278(g::root.x,g::root.y,g::root.w,185,main,5,rootSel);
    panelText202(tr("All progress is saved automatically.","El progreso se guarda automáticamente."),ui202::nativeFooterY,ui202::nativeFooterCenter,ui202::nativeFooterWidth,Font201::Menu,Align201::Center,0xaaaaaa);
    if(page==M::Options||page==M::Extras)
        rows278(g::childX,g::rowsY,page==M::Options?104:128,190,page==M::Options?opts:extras,5,menu13.selected);
    else if(page==M::Graphics||page==M::Audio||page==M::InGame||page==M::Controls){
        menu_ui::OptionRows options;
        options.build(menu13,gameSettings,true);
        const auto& rows=options.rows;
        if(page!=M::Controls)rows278(g::childX,g::rowsY,104,190,opts,5,options.parent);
        if(page==M::Controls){
            // Dedicated controls layout prevents the original overlapping panels
            // from obscuring the larger PSP header or other menu text.
            rows278(17,76,233,233,rows,menu13.entries(),menu13.selected,Font201::Small);
            panel202(g::project({263,76,200,125}));
            text278(tr("D-pad: Left / Right","Cruceta: Izq. / Der."),90,277,172,Font201::Small,Align201::Left,0xb0b0b0);
            text278(tr("L / R: Left / Right","L / R: Izq. / Der."),115,277,172,Font201::Small,Align201::Left,0xb0b0b0);
            text278(tr("Start: Pause","Start: Pausa"),140,277,172,Font201::Small,Align201::Left,0xb0b0b0);
            if(gameSettings.dualJump)text278(gameSettings.circleJump?tr("Classic: X / Circle","Clásico: X / Círculo"):tr("Fixed dual-jump layout","Salto doble: fijo"),165,277,172,Font201::Small,Align201::Left,0xb0b0b0);
        }else rows278(g::detailX,g::rowsY,114,320,rows,menu13.entries(),menu13.selected);
    }else if(page==M::Confirm){
        sceGuDisable(GU_TEXTURE_2D);sceGuEnable(GU_BLEND);sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
        gu::rectangle(screenLeft,0,roomScreenWidth,screenHeight,0x99000000);sceGuDisable(GU_BLEND);
        const int w=std::clamp(width278(tr("Are you sure?","¿Estás seguro?"),Font201::Menu)+28,143,300);
        panel202(g::project({g::childX,g::rowsY,w,96}));
        text278(tr("Are you sure?","¿Estás seguro?"),191,g::childX+14,w-28,Font201::Menu,Align201::Left,0x0000ff);
        const char* choices[]={tr("No","No"),tr("Yes","Sí")};
        for(int i=0;i<2;++i){const int y=216+i*25;if(i==menu13.selected)arrow278(g::childX+2,y+2);text278(choices[i],y,g::childX+14+(i==menu13.selected?5:0),w-28);}
    }
    if(error||saveBlocked14||saveError10||switchError15||optionsError14||saveRecovered14||airSave16){
        const char* status=error?tr("INVALID PACK","Paquete no válido"):saveBlocked14?tr("SAVE DAMAGED - BACKUP REQUIRED","Partida dañada. Restaura el respaldo"):airSave16?tr("LAND BEFORE SAVING","Aterriza antes de guardar"):saveRecovered14?tr("SAVE BACKUP RECOVERED","Respaldo recuperado"):tr("SAVE / OPTIONS ERROR","Error de guardado u opciones");
        gu::rectangle(screenLeft,250,roomScreenWidth,22,0xff171717);text278(status,333,240,456,Font201::Menu,Align201::Center);
    }
    sceGuScissor(0,0,480,screenHeight);
    if(page==M::Main)panelText202(JUMPKINGLET_VERSION,250,475,53,Font201::Small,Align201::Right,0xaaaaaa,190);
    return true;
}
void drawMenu(bool error,bool hud,const session09::Stats& stats,const assets::Pack& pack) {
    if(drawFront278(error,stats))return;
    using M=experience13::Menu;
    const auto page=menu13.page;
    const bool paused=menu13.pauseBackdrop();
    if(page==M::Intro){
        const unsigned black=ui202::introBlack(introAge202);
        if(black){sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_ALPHA_TEST);sceGuEnable(GU_BLEND);sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);gu::rectangle(0,0,480,272,black<<24);sceGuDisable(GU_BLEND);}
        // The original copyright is absent during the intro, so the paired
        // port credit is absent too. The logo's existing fade is unchanged.
        if(introAge202<ui202::introTextStart){const unsigned fade=hud252::fadeOut(introAge202,60);drawTitle273(fade,0);}
        const unsigned alpha=ui202::introAlpha(introAge202);
        if(alpha){
            panelText202(tr("Legend has it there is a","Cuenta la leyenda que hay una"),116,240,roomScreenWidth-12,Font201::Menu,Align201::Center,0xffffff,alpha);
            panelText202(tr("smoking hot babe at the top...","hermosa chica en la cima..."),136,240,roomScreenWidth-12,Font201::Menu,Align201::Center,0xffffff,alpha);
        }
        return;
    }
    if(!paused&&page!=M::Summary&&page!=M::Inventory&&page!=M::Credits&&page!=M::Attribution){
        if(hasTitle){const bool opening=page==M::Title;drawTitle273(opening?hud252::logoAlpha(titleFrames14):255,opening?hud252::logoOffset(titleFrames14):0);}
        else uiLabel("JUMPKINGLET",50,2);
        if(hasTitle&&controls11::originalSprites(pack)){
            if(ui202::headerCreditsVisible(page==M::Title))drawHeaderCredits();
        }else if(page==M::Main){
            // Do not add Nexile copyright to a separate custom campaign.
            const auto p=ui202::mainCredit;
            panelText202(ui202::authorCredit(),p.y,p.x,p.w,Font201::Menu,Align201::Left,ui202::headerCreditRgb);
        }
    }
    const auto labels=menu_ui::labels(gameSettings.spanish,false);
    const auto& mainRows=labels.main;
    const char* pauseRows[]={tr("Resume","Continuar"),tr("Options","Opciones"),tr("Extras","Extras"),tr("Save & Exit","Guardar y salir"),tr("Give Up","Abandonar")};
    static_assert(sizeof(mainRows)/sizeof(*mainRows)==experience13::Menu::mainCount&&sizeof(pauseRows)/sizeof(*pauseRows)==experience13::Menu::pauseCount);
    const auto& optionsRows=labels.options;
    const auto& extrasRows=labels.extras;
    int rootWidth=0;
    if(paused){
        const auto& metrics=uiFonts201?uiFonts201->metrics[0]:ui20::bitmapMetrics;
        for(const auto* row:pauseRows){char32_t glyphs[ui20::pageCapacity];
            const auto n=ui20::decodeLabel(row,glyphs,ui20::pageCapacity);rootWidth=std::max(rootWidth,ui20::width(metrics,glyphs,n));}
    }
    const auto mainBox=paused?menu_details::rootPanel(rootWidth):ui202::rootPanel(false);
    const auto child=ui202::detailPanel(paused);
    ui202::Panel parentPanel=mainBox;
    const auto pauseStack=pause_ui::stack(menu13);
    if(paused){
        if(page!=M::Pause||pauseAge203>=ui202::pauseContentAt){
            stats202(ui202::pauseStats,stats,pack);
            rows202(mainBox,pauseRows,5,pauseStack.layers[0].selected,page==M::Pause,Font201::Menu,0,true);
            if(pauseStack.count>=2&&page!=M::Confirm){
                const auto& layer=pauseStack.layers[1];
                const char* const* rows=layer.page==M::Options?optionsRows:extrasRows;
                parentPanel=pauseChild(mainBox,pauseStack.layers[0].selected,rows,5);
                rows202(parentPanel,rows,5,layer.selected,pauseStack.count==2,Font201::Menu,0,true);
            }
        }else panel202(mainBox);
        if(page!=M::Pause||pauseAge203>=ui202::pauseObjectiveAt){panel202(ui202::objective);
        panelText202(pack.world.roomCount==43&&controls11::originalSprites(pack)?tr("Objective: Get to the babe at the top!","Objetivo: ¡Llega a la chica de la cima!"):tr("Objective: Reach the top!","Objetivo: ¡Llega a la cima!"),241,240,412,Font201::Menu,Align201::Center);}
    }
    if(page==M::Title){if(titleFrames14>=hud252::readyTicks)panelText202(tr("PRESS START","PULSA START"),168,240,roomScreenWidth-12,Font201::Menu,Align201::Center,0xffffff,titlePressed252?hud252::pressAlpha(titlePress252):hud252::idleAlpha(titlePromptTicks211));}
    else if(page==M::Main)rows202(mainBox,mainRows,5,menu13.selected,true);
    else if(page==M::Options||page==M::Extras){
        const bool opt=page==M::Options;
        if(!paused){rows202(mainBox,mainRows,5,opt?3:2,false);
        rows202(child,opt?optionsRows:extrasRows,5,menu13.selected,true);}
    }else if(page==M::Graphics||page==M::Audio||page==M::InGame||page==M::Controls){
        menu_ui::OptionRows options;
        options.build(menu13,gameSettings,false);
        const auto& rows=options.rows;
        const int parent=options.parent;
        if(!paused)rows202(mainBox,mainRows,5,3,false);
        const bool controls=page==M::Controls;
        auto detail=paused?pauseChild(parentPanel,parent,rows,menu13.entries(),controls?18:0):child;
        if(paused&&controls){
            // One border; the control hint occupies a reserved footer.
            rows202(detail,rows,menu13.entries(),menu13.selected,true,Font201::Menu,18,true);
            panelText202(tr("L / R: left / right","L / R: izquierda / derecha"),detail.y+detail.h-17,detail.x+detail.w/2,detail.w-16,Font201::Small,Align201::Center,0xaaaaaa);
        }else{
            rows202(detail,rows,menu13.entries(),menu13.selected,true,Font201::Menu,0,paused);
            if(controls)panelText202(tr("L / R: left / right","L / R: izquierda / derecha"),235,240,440,Font201::Menu,Align201::Center,0xaaaaaa);
        }
    }else if(page==M::Confirm){
            // Confirmation is a modal, not a replacement for the pause panels.
            if(!paused){
                rows202(ui202::mainPanel,mainRows,5,1,false);
                sceGuDisable(GU_TEXTURE_2D);sceGuEnable(GU_BLEND);
                sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
                gu::rectangle(0,0,480,272,0x99000000);sceGuDisable(GU_BLEND);
            }
            const char* confirmRows[]={tr("Are you sure?","¿Estás seguro?"),tr("No","No"),tr("Delete save","Eliminar partida")};
            const auto confirm=paused?pauseChild(mainBox,4,confirmRows,3,4):ui202::Panel{208,116,248,68};
            panel202(confirm);
            panelText202(tr("Are you sure?","¿Estás seguro?"),confirm.y+5,confirm.x+12,confirm.w-24,Font201::Menu,Align201::Left,0x0000ff);
            const char* choices[]={tr("No","No"),paused?tr("Delete save","Eliminar partida"):tr("Yes","Sí")};
            for(int i=0;i<2;++i){const int y=confirm.y+24+i*18;const bool selected=i==menu13.selected;
                if(selected)arrow202(confirm.x+7,y+5,true);
                const int shift=selected?ui202::textOffset(0):0;
                panelText202(choices[i],y,confirm.x+24+shift,confirm.w-32-shift,Font201::Menu);}
    }else if(page==M::Summary||page==M::Inventory||page==M::Credits||page==M::Attribution){
        psp_menu_details::draw({page,menu13.selected,menu13.creditsPage,gameSettings.spanish,paused,
            gameSettings.disabledOutfits,stats,campaignLabel(pack),uiFonts201,mainBox,parentPanel},menuDetailOps);
    }
    if(!paused&&page!=M::Title)panelText202(tr("All progress is saved automatically.","El progreso se guarda automáticamente."),ui202::originalFooterY,240,440,Font201::Menu,Align201::Center,0x999999);
    if(!paused&&page==M::Title)panelText202(JUMPKINGLET_VERSION,252,467,65,Font201::Menu,Align201::Right,0x999999);
    const char* status=error?tr("INVALID PACK","Paquete no válido"):switchError15?tr("SAVE FAILED - SLOT NOT CHANGED","Error al guardar. Se conserva la partida activa"):saveBlocked14?tr("SAVE DAMAGED - BACKUP REQUIRED","Partida dañada. Restaura el respaldo"):optionsError14?tr("OPTIONS SAVE ERROR","Error al guardar opciones"):saveError10?tr("SAVE ERROR","Error de guardado"):saveRecovered14?tr("SAVE BACKUP RECOVERED","Respaldo de partida recuperado"):airSave16?tr("LAND BEFORE SAVING OR SWITCHING","Aterriza antes de guardar o cambiar de partida"):nullptr;
    if(status){const int y=paused?218:249;gu::rectangle(0,y,480,15,0xff171717);panelText202(status,y,240,468,Font201::Menu,Align201::Center);}
    if(hud&&!paused&&page==M::Title)uiLabel(tr("HUD ON","HUD activo"),258,1,48);
}
const assets::Npc* nearbyNpc(const assets::Pack& pack, const platformer::Player& player) {
    using namespace platformer;
    const int room = roomOf(player);
    const int x = (player.x + bodyWidth / 2) / unit;
    const int y = (player.y + bodyHeight) / unit - room * roomHeight;
    for (const auto& npc : pack.roomInfo[room].npcs)
        if (npc.lines && std::abs(x - npc.x) <= 28 && std::abs(y - npc.y) <= 24)
            return &npc;
    if(npc13&&pack.world.roomCount==43&&controls11::originalSprites(pack))for(unsigned k=0;k<3;++k){const auto& n=npcArt13.records[k];if(n.lines&&n.screen==43-room&&std::abs(x-int(n.x))<=40&&std::abs(y-int(n.y))<=32)return &npcDialog13[k];}
    return nullptr;
}

