// Private implementation fragment. Included once inside psp_main.cpp's anonymous namespace.
// Keep include order; shared state has translation-unit lifetime.
// Font resources, text, dialogue and location labels.

using psp_effects::Dust;
using psp_effects::label;

// preview08: optional local title art and font, static to avoid stack/heap pressure.
alignas(64) static std::uint16_t titleArt[512*128];
alignas(64) static std::uint16_t uiFont[256*128];
static bool hasTitle, hasFont;
struct SpriteGlyph11 { std::int16_t x,y,w,h,cx,cy,left,body,right,spacing; };
struct SpriteFont11 { std::uint16_t pixels[128*256]; SpriteGlyph11 glyphs[95]; };
static_assert(sizeof(SpriteGlyph11)==20 && sizeof(SpriteFont11)==67436);
alignas(64) static SpriteFont11 spriteFont11;
static bool hasSpriteFont11;

using psp_sidecar::readUi;
using psp_sidecar::loadSidecar20;

void uiBegin(const std::uint16_t* pixels, int w, int h) {
    sceGuEnable(GU_TEXTURE_2D);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    texture(pixels, GU_PSM_4444, w, h);
    extraFlush212();
}
void uiEnd() { sceGuDisable(GU_BLEND); sceGuDisable(GU_TEXTURE_2D); }

void legacyUiLabel(const char* text, int y, int scale, int center=240, bool leftAlign=false, unsigned opacity=255) {
    if(!opacity)return;
    const auto tint=[&](){if(opacity<255){sceGuColor((opacity<<24)|0x00ffffff);sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGBA);}};
    const auto finish=[&](){if(opacity<255){sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);sceGuColor(0xffffffff);}uiEnd();};
    if (hasSpriteFont11) {
        auto glyph=[](char ch)->const SpriteGlyph11& {
            unsigned c=static_cast<unsigned char>(ch);
            return spriteFont11.glyphs[(c>=32 && c<=126 ? c : 35)-32];
        };
        int width=0, pen=0; bool first=true;
        for (const char* p=text; *p; ++p) {
            const auto& g=glyph(*p);
            pen += first ? (g.left>0 ? g.left : 0) : g.spacing+g.left;
            width=pen+g.body+(g.right>0?g.right:0);
            pen+=g.body+g.right; first=false;
        }
        int x=leftAlign ? center : center-width*scale/2; pen=0; first=true;
        uiBegin(spriteFont11.pixels,128,256); tint();
        SpriteBatch textBatch(int(std::strlen(text)));
        for (;*text;++text) {
            const auto& g=glyph(*text);
            pen += first ? (g.left>0 ? g.left : 0) : g.spacing+g.left;
            if (*text!=' ' && g.w>0 && g.h>0) {
                int px=x+(pen+g.cx)*scale, py=y+g.cy*scale;
                textBatch.add(g.x,g.y,g.x+g.w,g.y+g.h,px,py,px+g.w*scale,py+g.h*scale);
            }
            pen+=g.body+g.right; first=false;
        }
        textBatch.draw(); finish(); return;
    }
    if (!hasFont) { if(opacity>=128)label(text, y, scale, 0xfff7f4e8, leftAlign ? center+int(std::strlen(text))*3*scale : center); return; }
    const int len = std::strlen(text), advance=11*scale;
    int x = leftAlign ? center : center-len*advance/2-3*scale;
    uiBegin(uiFont,256,128); tint();
    SpriteBatch textBatch(len);
    for (; *text; ++text,x+=advance) {
        const unsigned int c=static_cast<unsigned char>(*text);
        if(c<=32 || c>126) continue;
        const int i=c-32,u=(i%16)*16,v=(i/16)*16;
        textBatch.add(u,v,u+16,v+16,x,y,x+16*scale,y+16*scale);
    }
    textBatch.draw(); finish();
}
using psp_text::Font201;
using psp_text::Align201;
static constexpr psp_text::Ops textDrawOps{uiBegin, uiEnd, legacyUiLabel, label};
static void drawStyledText(const char32_t* text,unsigned total,unsigned visible,int y,int anchor,
        Font201 font,Align201 align,unsigned opacity=255,unsigned rgb=0x00ffffff,bool logicalMenu=false){
    psp_text::draw(uiFonts201,textDrawOps,text,total,visible,y,anchor,font,align,opacity,rgb,logicalMenu);
}

static void uiLabel(const char* text, int y, int scale, int anchor=240, bool leftAlign=false,
                    int maxWidth=440) {
    char32_t glyphs[ui20::pageCapacity];
    unsigned length=ui20::decodeLabel(text,glyphs,ui20::pageCapacity);
    const auto& metrics=uiFonts201?uiFonts201->metrics[scale==2?0:1]:ui20::bitmapMetrics;
    const int viewport=leftAlign?472-anchor:2*std::min(anchor-8,472-anchor);
    length=ui20::fit(metrics,glyphs,length,std::min(maxWidth,viewport));
    drawStyledText(glyphs,length,length,y,anchor,scale==2?Font201::Menu:Font201::Small,
                  leftAlign?Align201::Left:Align201::Center);
}

// Out-of-band progress page, not included in graphics timing or hashes.
static void progress222(const char* phase,unsigned percent,unsigned done=0,unsigned total=0){
    if(!diag222)return;
    sceGuStart(GU_DIRECT,list);texMode212=-1;
    sceGuScissor(0,0,480,272);sceGuClearColor(0xff141414);sceGuClear(GU_COLOR_BUFFER_BIT);
    uiLabel("JUMPKINGLET HARDWARE DIAGNOSTICS",35,2);
    uiLabel(phase,88,2);
    char line[96];
    std::snprintf(line,sizeof(line),"%u%%   %u/%u",percent,done,total);uiLabel(line,125,1);
    gu::rectangle(40,148,400,12,0xff444444);if(percent)gu::rectangle(40,148,int(4*std::min(100u,percent)),12,0xff55b788);
    unsigned sec=unsigned((sceKernelGetSystemTimeWide()-diagStart222)/1000000);
    const unsigned eta=std::min(5999u,percent?unsigned(uint64_t(sec)*(100-std::min(100u,percent))/percent):0u);
    std::snprintf(line,sizeof(line),"ELAPSED %02u:%02u",sec/60,sec%60);uiLabel(line,174,1);
    uiLabel("EST",190,1);if(percent)std::snprintf(line,sizeof(line),"%02u:%02u",eta/60,eta%60);else std::snprintf(line,sizeof(line),"--:--");uiLabel(line,204,1);
    uiLabel("CIRCLE: CANCEL TESTS",235,1);
    sceGuFinish();sceGuSync(GU_SYNC_FINISH,GU_SYNC_WHAT_DONE);sceDisplayWaitVblankStart();sceGuSwapBuffers();
}
static void drawDialogue20() {
    if (!npcData20) return;
    const char* text=conversation20.text(*npcData20,gameSettings.spanish);
    if (!text) return;
    const auto& npc=npcData20->npcs[conversation20.active];
    const unsigned visible=std::min<unsigned>(conversation20.revealed(*npcData20),std::strlen(text));
    char32_t glyphs[ui20::pageCapacity];
    unsigned length=0;
    for (; text[length] && length<ui20::pageCapacity; ++length)
        glyphs[length]=text[length]=='\n'?U' ':ui20::fromDialogue(static_cast<unsigned char>(text[length]));
    const auto& metrics=uiFonts201?uiFonts201->metrics[3]:ui20::bitmapMetrics;
    const int maxWidth=screenPixels(npc.bubbleW*platformer::unit);
    const auto bubble=ui20::wrap(metrics,glyphs,length,maxWidth);
    const auto layout=ui20::dialoguePlacement(screenLeft,roomScreenWidth,
        screenLeft+screenPixels((npc.x+((npc.anchor&2)?npc.w/2:-npc.w/2))*platformer::unit)+((npc.anchor&1)?8:-8),
        screenPixels((npc.y-40)*platformer::unit),
        maxWidth,bubble.count,bool(npc.anchor&1),bool(npc.anchor&4));
    sceGuScissor(screenLeft,0,roomScreenWidth,screenHeight);
    for (unsigned i=0; i<bubble.count; ++i) {
        const auto& row=bubble.rows[i];
        if (row.start>=visible) break;
        drawStyledText(glyphs+row.start,row.end-row.start,std::min(visible,row.end)-row.start,
            layout.y+int(i)*ui20::dialogueLeading,layout.anchor,Font201::Dialogue,
            layout.extendsRight?Align201::Left:Align201::Right);
    }
    sceGuScissor(0,0,480,screenHeight);
}

static void drawLocationLabel(const char* fallback) {
    char32_t glyphs[ui20::pageCapacity]{};
    unsigned length=0;
    const char* text=npcData20&&(!location11.small||gameSettings.spanish)?dialogue20::title(*npcData20,location11.titleScreen(),gameSettings.spanish):nullptr;
    if (text) {
        while (*text && length<ui20::pageCapacity)
            glyphs[length++]=ui20::fromDialogue(static_cast<unsigned char>(*text++));
    } else {
        while (*fallback && length<ui20::pageCapacity) glyphs[length++]=ui20::utf8(fallback);
    }
    const unsigned alpha=location11.opacity();
    if(location11.small){drawStyledText(glyphs,length,length,screenHeight-19,screenLeft+8,Font201::Small,Align201::Left,hud252::locationOpacity(alpha));return;}
    for(unsigned i=0;i<length;++i)glyphs[i]=ui20::uppercase(glyphs[i]);
    const int centerY=screenHeight/2;
    drawStyledText(glyphs,length,length,centerY-8,240,Font201::Title,Align201::Center,alpha);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
    const int width=uiFonts201?ui20::width(uiFonts201->metrics[2],glyphs,length):int(length)*6;
    const int side=ui202::titleLine(width,roomScreenWidth);
    if(side>0){
        gu::rectangle(240-width/2-8-side,centerY,side,1,(alpha<<24)|0x00ffffff);
        gu::rectangle(240+(width+1)/2+8,centerY,side,1,(alpha<<24)|0x00ffffff);
    }
    sceGuDisable(GU_BLEND);
}

