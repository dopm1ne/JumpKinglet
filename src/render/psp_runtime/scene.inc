// Private implementation fragment. Included once inside psp_main.cpp's anonymous namespace.
// Keep include order; shared state has translation-unit lifetime.
// Scene textures, layers, sprites, NPC and weather.

using gu::TexturedVertex;
using gu::sprite;
using gu::SpriteBatch;

// Only diagnostic builds can vary synchronization or layer composition.
#if JK_DEV_TOOLS
static unsigned auditTextureSync=0;
static int auditPropBehind=-1;
static bool auditHideScrollFront=false;
#else
static constexpr unsigned auditTextureSync=0;
static constexpr int auditPropBehind=-1;
static constexpr bool auditHideScrollFront=false;
#endif
void texture(const std::uint16_t* pixels, int format, int width, int height) {
    lastIndices232=nullptr;lastPalette232=nullptr;
    if(perfMode212==perf233::candidate||!(perfMode212&1)||texMode212!=format){sceGuTexMode(format, 0, 0, GU_TRUE);texMode212=format;}
    sceGuTexImage(0, width, height, width, pixels);
    if(perfMode212==0 || perfMode212==perf233::candidate || (auditTextureSync&4u))sceGuTexFlush(); // explicit on native fallback and candidate
}

// Keep original formats and UVs. Palette words have the same native format as the source.
static void texture231(const uint16_t* pixels,int format,int w,int h,int key){
    if((perfMode212&16)&&clutRoom231.ready&&clutKey233.mode==perfMode212&&clutKey233.pixels==scroll19.pixels()&&scroll19.header()&&clutRoom231.header.screen==scroll19.header()->screen&&key>=0&&unsigned(key)<clutRoom231.header.count){
        const auto& e=clutRoom231.header.e[key];
        if(e.w==unsigned(w)&&e.h==unsigned(h)&&e.format==unsigned(format)){
            const int f=e.bits==4?GU_PSM_T4:GU_PSM_T8;
            const bool cache=perfMode212&perf232::states;
            const void* palette=clutRoom231.data+e.palette;
            const void* indices=((perfMode212&perf232::residency)&&resident232[key])?resident232[key]:clutRoom231.data+e.indices;
            if(!cache||texMode212!=f){sceGuTexMode(f,0,0,GU_TRUE);texMode212=f;}else ++stateHits232;
            if(!cache||palette!=lastPalette232||format!=lastPaletteFormat232||int(e.bits)!=lastPaletteBits232){
                sceGuClutMode(format,0,e.bits==4?0x0f:0xff,0);sceGuClutLoad(e.bits==4?2:32,palette);
                if(auditTextureSync&2u)sceGuTexFlush();
                lastPalette232=palette;lastPaletteFormat232=format;lastPaletteBits232=e.bits;
            }else ++stateHits232;
            if(!cache||indices!=lastIndices232||w!=lastW232||h!=lastH232||int(e.tbw)!=lastTbw232){sceGuTexImage(0,w,h,e.tbw,indices);if(!cache||(auditTextureSync&1u))sceGuTexFlush();lastIndices232=indices;lastW232=w;lastH232=h;lastTbw232=e.tbw;}else ++stateHits232;
            ++clutBinds231;return;
        }
    }
    texture(pixels,format,w,h);
}
static uint32_t layerStart231(){return layerProfile231.active?sceKernelGetSystemTimeLow():0;}
static void layerEnd231(int key,uint32_t start,unsigned draws){if(layerProfile231.active&&key>=0&&key<12){++layerProfile231.binds[key];layerProfile231.draws[key]+=draws;layerProfile231.cpu[key]+=sceKernelGetSystemTimeLow()-start;}}

using AnimationPlayer = animation18::AnimationPlayer;

struct AmbientFrame13 {uint16_t u,v,ticks;};
struct NpcRecord13 {uint16_t screen,x,y,w,h,count,lines,reserved;AmbientFrame13 frame[16];char text[3][28];};
static_assert(sizeof(NpcRecord13)==196);
struct NpcArt13 {uint16_t pixels[256*128];NpcRecord13 records[3];};
alignas(64) static NpcArt13 npcArt13;
alignas(64) static uint16_t waterArt13[2][512*128],snowArt13[128*128];
static bool water13=false,snow13=false,npc13=false;
struct PropType14 {uint16_t u,v,w,h,cx,cy,count,random,duration[64];};
struct PropInstance14 {uint16_t screen,type;int16_t x,y;uint16_t flip,reserved;};
struct PropArt14 {uint16_t pixels[512*512];uint16_t types,instances,magic,reserved;PropType14 type[16];PropInstance14 item[256];};
static_assert(sizeof(PropType14)==144&&sizeof(PropInstance14)==12&&sizeof(PropArt14)==529672);
alignas(64) static PropArt14 props14;
static bool hasProps14=false;
alignas(64) static special15::Data specialArt15;
static bool hasSpecial15=false;
static bool validateProps14(){if(props14.magic!=0x1414||props14.types<1||props14.types>16||props14.instances>256)return false;
 for(unsigned i=0;i<props14.types;++i){const auto& t=props14.type[i];if(!t.w||!t.h||!t.cx||!t.cy||!t.count||t.count>64||uint64_t(t.u)+uint64_t(t.w)*t.cx>512||uint64_t(t.v)+uint64_t(t.h)*t.cy>512||t.random>1)return false;for(unsigned j=0;j<t.count;++j)if(!t.duration[j])return false;}
 for(unsigned i=0;i<props14.instances;++i){const auto& n=props14.item[i];if(n.screen<1||n.screen>43||n.type>=props14.types||n.x<-512||n.x>512||n.y<-512||n.y>512||n.flip>1)return false;}return true;}
// Original PC lifecycle registers ordinary props before the player.
        // Static foreground, weather and special entities keep their own passes.
        // The diagnostic can reverse one instance without changing production.
static bool propBehindPlayer(unsigned i) {
    return int(i)!=auditPropBehind;
}
static void drawProps14(int screen,unsigned tick,bool behind=false){using namespace platformer;int count=0;for(unsigned i=0;i<props14.instances;++i)if(props14.item[i].screen==screen && (behind==propBehindPlayer(i)))++count;if(!count)return;texture(props14.pixels,GU_PSM_4444,512,512);extraFlush212();SpriteBatch batch(count);
 for(unsigned i=0;i<props14.instances;++i){const auto& n=props14.item[i];if(n.screen!=screen || behind!=propBehindPlayer(i))continue;const auto& t=props14.type[n.type];unsigned total=0;for(unsigned j=0;j<t.count;++j)total+=t.duration[j];unsigned phase=(tick+(t.random?i*7919u:0u))%total,f=0;while(f+1<t.count&&phase>=t.duration[f])phase-=t.duration[f++];f%=unsigned(t.cx)*t.cy;int u=t.u+(f%t.cx)*t.w,v=t.v+(f/t.cx)*t.h;
 batch.add(n.flip?u+t.w:u,v,n.flip?u:u+t.w,v+t.h,screenLeft+screenPixels(n.x*unit),screenPixels(n.y*unit),screenLeft+screenPixels((n.x+t.w)*unit),screenPixels((n.y+t.h)*unit));}batch.draw();}

static assets::Npc npcDialog13[3]{};
static const dialogue20::Data* npcData20 = nullptr;
static dialogue20::Conversation conversation20;
static raven210::Flight ravenFlight210;
alignas(64) static uint16_t ravenArt210[raven210::texW*raven210::texH];
static bool hasRaven210=false;
static const weather20::Data* weatherData20 = nullptr;

static void drawNpcs20(int screen, uint32_t tick) {
    for (unsigned i = 0; i < dialogue20::npcCount; ++i) {
        const auto& n = npcData20->npcs[i];
        if (n.screen != screen) continue;
        texture(npcData20->atlas, GU_PSM_4444, 256, 256);
        extraFlush212();
        const bool speaks = conversation20.active == int(i);
        const auto& f = speaks
            ? dialogue20::frameAt(n.talk, n.talkCount, conversation20.talkTick)
            : dialogue20::frameAt(n.idle, n.idleCount, tick);
        const bool flip = i == 0; // Preserve the established Old Man orientation.
        const int x = n.x - n.w / 2, y = n.y - n.h;
        using platformer::unit;
        sprite(flip ? f.u + n.w : f.u, f.v, flip ? f.u : f.u + n.w, f.v + n.h,
               screenLeft + screenPixels(x * unit), screenPixels(y * unit),
               screenLeft + screenPixels((x + n.w) * unit), screenPixels((y + n.h) * unit));
    }
}

static void drawRaven20(int screen, uint32_t flags) {
    using platformer::unit;
    const auto ring=dialogue20::ringRect(npcData20->perches[dialogue20::ravenCount-1]);
    if(dialogue20::ringVisible(flags)&&ring.screen==screen){
        const int u=npcData20->ravenU+64,v=npcData20->ravenV;
        texture(npcData20->atlas,GU_PSM_4444,256,256);extraFlush212();
        sprite(u,v,u+ring.w,v+ring.h,screenLeft+screenPixels(ring.x*unit),screenPixels(ring.y*unit),
               screenLeft+screenPixels((ring.x+ring.w)*unit),screenPixels((ring.y+ring.h)*unit));
    }
    if(hasRaven210 && ravenFlight210.visible(screen,flags)){
        const auto d=ravenFlight210.offset();const bool flip=ravenFlight210.left;
        const int x=ravenFlight210.x+(flip?-d.x:d.x),y=ravenFlight210.y+d.y;
        const int u=ravenFlight210.u(),v=ravenFlight210.v();
        texture(ravenArt210,GU_PSM_4444,raven210::texW,raven210::texH);extraFlush212();
        using platformer::unit;
        sprite(u+(flip?48:0),v,u+(flip?0:48),v+32,
          screenLeft+screenPixels(x*unit),screenPixels(y*unit),
          screenLeft+screenPixels((x+48)*unit),screenPixels((y+32)*unit));
        return;
    }
    const unsigned stage = (flags & dialogue20::ravenMask) >> 26;
    if (stage >= dialogue20::ravenCount || (stage<dialogue20::ravenCount-1&&(flags & (dialogue20::goldRing | dialogue20::shoes)))) return;
    const auto& p = npcData20->perches[stage];
    if (p.screen != screen) return;
    const int w=32,h=32;
    const int u=npcData20->ravenU+(p.treasure?32:0),v=npcData20->ravenV;
    const int x=p.x-w/2,y=raven210::centeredTop(p.y,h);
    texture(npcData20->atlas, GU_PSM_4444, 256, 256);
    extraFlush212();
    using platformer::unit;
    const bool flip = p.lookLeft!=0;
    sprite(u+(flip?w:0),v,u+(flip?0:w),v+h,
           screenLeft+screenPixels(x*unit),screenPixels(y*unit),
           screenLeft+screenPixels((x+w)*unit),screenPixels((y+h)*unit));
}

static void ambient13(const assets::Pack& pack,int screen,unsigned tick,uint32_t flags){
    if(pack.world.roomCount!=43 || !controls11::originalSprites(pack))return;
    using namespace platformer;
    if(!hasProps14&&water13&&screen==1){texture(waterArt13[(tick/12)%2],GU_PSM_4444,512,128);extraFlush212();sprite(0,0,442,75,screenLeft,screenPixels(283*unit),screenLeft+screenPixels(442*unit),screenPixels(358*unit));}
    if(hasProps14)drawProps14(screen,tick);
    if(npcData20){drawNpcs20(screen,tick);drawRaven20(screen,flags);return;}
    if(npc13){texture(npcArt13.pixels,GU_PSM_4444,256,128);extraFlush212();for(const auto& n:npcArt13.records){if(n.screen!=screen)continue;unsigned total=0;for(unsigned i=0;i<n.count;++i)total+=n.frame[i].ticks;if(!total)continue;unsigned t=tick%total,i=0;while(i+1<n.count&&t>=n.frame[i].ticks)t-=n.frame[i++].ticks;auto f=n.frame[i];int x=n.x-n.w/2,y=n.y-n.h;sprite(screen==1?f.u+n.w:f.u,f.v,screen==1?f.u:f.u+n.w,f.v+n.h,screenLeft+screenPixels(x*unit),screenPixels(y*unit),screenLeft+screenPixels((x+n.w)*unit),screenPixels((y+n.h)*unit));}}
}
static void weather13(const assets::Pack& pack,int screen,unsigned tick){
    if(!snow13||pack.world.roomCount!=43||!controls11::originalSprites(pack))return;
    if(screen<27||screen>31)return;
    using namespace platformer;texture(snowArt13,GU_PSM_4444,128,128);extraFlush212();SpriteBatch batch(30);int ox=int((tick/3)%120),oy=int((tick/2)%120);for(int y=-120+oy;y<360;y+=120)for(int x=-120+ox;x<480;x+=120)batch.add(0,0,120,120,screenLeft+screenPixels(x*unit),screenPixels(y*unit),screenLeft+screenPixels((x+120)*unit),screenPixels((y+120)*unit));batch.draw();
}

static void drawWeather20(int screen, uint32_t tick, bool foreground) {
    if (screen < 1 || screen > int(weather20::rooms)) return;
    const auto& r = weatherData20->screens[screen - 1];
    if (!r.count) return;
    const auto& effect = weatherData20->effects[r.group];
    if (bool(effect.foreground) != foreground) return;
    texture(weatherData20->pixels[r.group], GU_PSM_4444, 256, 256);
    extraFlush212();
    const unsigned frame = weather20::frame(effect, tick);
    const int u = int(frame % 2) * 128, v = int(frame / 2) * 128;
    using platformer::unit;
    constexpr int tile = weather20::tile;
    SpriteBatch batch(r.sprites);
    for (unsigned i = r.first; i < r.first + r.count; ++i) {
        const auto& rect = weatherData20->rects[i];
        for (int y = rect.y0 / tile * tile; y < rect.y1; y += tile) {
            const int y0 = std::max(y, int(rect.y0)), y1 = std::min(y + tile, int(rect.y1));
            for (int x = rect.x0 / tile * tile; x < rect.x1; x += tile) {
                const int x0 = std::max(x, int(rect.x0)), x1 = std::min(x + tile, int(rect.x1));
                batch.add(u+x0-x,v+y0-y,u+x1-x,v+y1-y,
                    screenLeft+screenPixels(x0*unit),screenPixels(y0*unit),
                    screenLeft+screenPixels(x1*unit),screenPixels(y1*unit));
            }
        }
    }
    batch.draw();
}
static unsigned selectedFrame15(const assets::Pack& pack,const platformer::Player& player,const AnimationPlayer& animation){
    return animation18::selected(pack,player,animation,controls11::originalSprites(pack),profile11);
}
static void drawSpecial15(const assets::Pack& pack,const platformer::Player& player,int screen,uint32_t inventory,bool walls){
 if(!hasSpecial15||pack.world.roomCount!=43||!controls11::originalSprites(pack))return;
 using namespace platformer;bool bound=false;
 for(unsigned i=0;i<specialArt15.count;++i){const auto& e=specialArt15.entries[i];if(e.screen!=screen||bool(e.kind==0)!=walls)continue;
  if(walls?special15::touches(e,player,screen):bool(inventory&(1u<<e.bit)))continue;
  if(!bound){texture(specialArt15.pixels,GU_PSM_4444,512,256);extraFlush212();bound=true;}
  sprite(e.u,e.v,e.u+e.w,e.v+e.h,screenLeft+screenPixels(e.x*unit),screenPixels(e.y*unit),screenLeft+screenPixels((e.x+e.w)*unit),screenPixels((e.y+e.h)*unit));
 }
}
static void drawScroll19(bool front,unsigned tick){
    const auto* h=scroll19.header();const auto* pixels=scroll19.pixels();if(!h)return;
    using namespace platformer;
    for(unsigned i=0;i<h->count;++i){const auto& l=h->layer[i];if(bool(l.front)!=front||(serialKey232>=0&&serialKey232!=4+int(i)))continue;
        unsigned f=parallax19::frame(l,tick,gameSettings.parallax);int u=int(f%l.cx*l.w),v=int(f/l.cx*l.h);
        int w=int(l.w),hh=int(l.h),y=l.position,p=parallax19::period(l),x=parallax19::phase(l,tick,gameSettings.parallax);
        // Repeat cloud strips; an animated bird traverses the room once per period.
        while(x>0)x-=p;
        if((perfMode212&perf232::alpha)&&!(perfMode212&16u)&&cull232.header==h&&cull232.emptySheet[i]){++alphaSkips232;continue;}
        const auto ts=layerStart231();unsigned draws=0;texture231(pixels+l.offset/2,GU_PSM_4444,int(l.tw),int(l.th),4+int(i));extraFlush212();
        for(;x<roomWidth;x+=p){if(x+w<=0)continue;
            perf232::Rect dest{screenLeft+screenPixels(x*unit),screenPixels(y*unit),screenLeft+screenPixels((x+w)*unit),screenPixels((y+hh)*unit)};
            if(!(perfMode212&perf232::occlusion)){++draws;sprite(u,v,u+w,v+hh,dest.x0,dest.y0,dest.x1,dest.y1);continue;}
            const perf232::Rect originalScissor{screenLeft,0,screenLeft+roomScreenWidth,screenHeight};
            auto clip=perf232::intersect(dest,originalScissor);const auto original=clip;
            if((perfMode212&perf232::occlusion)&&!front&&cull232.header==h){
                for(int k=0;k<2;++k){auto b=cull232.opaque[k];if(b.empty())continue;
                    const int y0=k?screenPixels(256*unit):0,y1=k?screenHeight:screenPixels(256*unit),logicalH=k?roomHeight-256:256;
                    // Erode both boundaries: any ambiguous GE sample remains drawn.
                    perf232::Rect cover{originalScissor.x0,y0+(b.y0+1)*(y1-y0)/logicalH+2,originalScissor.x1,y0+std::max(0,b.y1-1)*(y1-y0)/logicalH-2};
                    clip=perf232::omitCovered(clip,cover);if(clip.empty())break;}
                if(clip.empty()){++occlusionSkips232;continue;}}
            const bool clipped=(perfMode212&perf232::occlusion)&&perf232::area(clip)<perf232::area(original);
            if(clipped){
                clippedPixels232+=unsigned(perf232::area(original)-perf232::area(clip));
                const auto scissor = psp_viewport::scissorFromBounds(clip.x0, clip.y0, clip.x1, clip.y1);
                sceGuScissor(scissor.x, scissor.y, scissor.width, scissor.height);
            }
            ++draws;sprite(u,v,u+w,v+hh,dest.x0,dest.y0,dest.x1,dest.y1);
            if(clipped)sceGuScissor(screenLeft,0,roomScreenWidth,screenHeight);
        }
        layerEnd231(4+int(i),ts,draws);
    }
}
// Adapter retains runtime texture-state ownership; renderer has no globals.
static unsigned drawObservedScene259(const uint16_t* page,const uint16_t* front,
        const cinematic257::preview::Data* actorData,const cinematic257::sky::Data* skyData,unsigned t,bool useVram=false,unsigned wear=0){
    const auto result=psp_ending::draw({page,front,actorData,skyData,
        actorData==liveActor259?liveWear291:nullptr,useVram?&vram212:nullptr,t,wear},
        {texture,extraFlush212});
    endingWearDraws291[0]=result.wear[0];endingWearDraws291[1]=result.wear[1];
    return result.actors;
}

void drawImported(const assets::Pack& pack, const std::uint16_t* page, const std::uint16_t* front,
                  const psp_viewport::ScenePose& pose, const AnimationPlayer& animation, bool reload,
                  uint32_t inventory,uint32_t flags) {
    using namespace assets;
    using namespace platformer;
    const int split = screenPixels(pageTop * unit);
    const int end = screenLeft + roomScreenWidth;
    const auto drawRoom = [&](const std::uint16_t* pixels, int format, unsigned skip=0,int key=-1) {
        if(!(skip&1)){const auto ts=layerStart231();texture231(pixels, format, pageWidth, pageTop,key);
        sprite(0, 0, roomWidth, pageTop, screenLeft, 0, end, split);layerEnd231(key,ts,1);}else ++skipped230;
        if(!(skip&2)){const auto ts=layerStart231();texture231(pixels + pageWidth * pageTop, format, pageWidth, pageBottom,key<0?-1:key+1);
        sprite(0, 0, roomWidth, roomHeight - pageTop, screenLeft, split, end, screenHeight);layerEnd231(key<0?-1:key+1,ts,1);}else ++skipped230;
    };
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    if (reload)
        sceGuTexFlush();
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
    const auto* scrollPixels=scroll19.pixels();
    drawRoom(vramPage212(0,scrollPixels?scrollPixels:page), GU_PSM_5650,0,scrollPixels?0:-1);
    if(perfMode212&2){sceGuAlphaFunc(GU_GREATER,0,0xff);sceGuEnable(GU_ALPHA_TEST);}

    sceGuScissor(screenLeft, 0, roomScreenWidth, screenHeight);
    if(scrollPixels){
        sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);sceGuEnable(GU_BLEND);
        sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
        drawScroll19(false,animation.sceneTick);extraFlush212();
        const unsigned skip=(perfMode212&8)?empty230.mask[0]:0;
        drawRoom(vramPage212(1,scrollPixels+parallax19::pageBytes/2,skip),GU_PSM_4444,skip,2);
    }
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    const auto& player = pose.player;
    const int room = pose.room;
    const int screen = 43 - room;
    if (weatherData20) drawWeather20(screen, animation.sceneTick, false);
    if(hasProps14&&pack.world.roomCount==43&&controls11::originalSprites(pack))drawProps14(screen,animation.sceneTick,true);
    texture(pack.atlas.data(), pack.richSprites ? GU_PSM_8888 : GU_PSM_4444,
            pack.atlasWidth, pack.atlasWidth);
    SpriteBatch atlasBatch(assets::sceneryPerRoom+assets::maxNpcs+1);
    const auto drawFrame = [&](unsigned int cell, int anchorX, int anchorY, bool flip,bool pc=false) {
        const auto& f = pack.sprites[cell];
        const auto origin=animation18::spriteOrigin(anchorX,anchorY,flip?f.width-f.pivotX:f.pivotX,f.pivotY,pc);
        const int x=origin.x,y=origin.y;
        const int u2 = f.u + f.width;
        atlasBatch.add(flip ? u2 : f.u, f.v, flip ? f.u : u2, f.v + f.height,
               screenLeft + screenPixels(x), screenPixels(y),
               screenLeft + screenPixels(x + f.width * unit),
               screenPixels(y + f.height * unit));
    };
    for (const auto& item : pack.scenery[room]) {
        if (item.count && !(hasProps14&&pack.world.roomCount==43&&controls11::originalSprites(pack)))
            drawFrame(item.first + animation.sceneTick / item.ticks % item.count,
                      item.x * unit, item.y * unit, false);
    }
    for (const auto& npc : pack.roomInfo[room].npcs) {
        if (npc.lines)
            drawFrame(npc.cell, npc.x * unit, npc.y * unit, false);
    }
    auto frame=selectedFrame15(pack,player,animation);
    const bool stockMotion=!ending232.active&&controls11::originalSprites(pack);
    const bool pcMotion=stockMotion&&motion268==3;
    const auto visual=animation18::presentation(player,animation,stockMotion?motion268:0);
    const int kingX=visual.x+bodyWidth/2;
    const int foot=visual.y+bodyHeight-room*roomHeight*unit;
    const bool couple251=endingArt240&&ending232.active&&room==0&&ending232.age>=360;
    if(!couple251)drawFrame(frame, kingX, foot, animation.left,pcMotion);
    atlasBatch.draw();
    session09::Stats wear251{};wear251.inventory=inventory;wear251.awards=flags;
    if(ending232.active&&ending232.age>=300)wear251.awards|=perf232::victoryFlag;
    const unsigned items251[]{outfit251::Cap,outfit251::Crown,outfit251::Shoes};
    if(!couple251&&pack.richSprites&&pack.atlasWidth==256&&controls11::originalSprites(pack)&&frame>=19&&frame<=34){
        const auto& f=pack.sprites[frame];
        if(f.width==48&&f.height==48){for(unsigned i=0;i<3;++i){
            if(!outfitReady251[i]||!outfit251::enabled(wear251,(ending232.active&&ending232.age>=300)?gameSettings.disabledOutfits&~(1u<<outfit251::Crown):gameSettings.disabledOutfits,items251[i]))continue;
            texture(reinterpret_cast<const uint16_t*>(outfitArt251[i]),GU_PSM_8888,256,256);extraFlush212();
            const auto origin=animation18::spriteOrigin(kingX,foot,animation.left?f.width-f.pivotX:f.pivotX,f.pivotY,pcMotion);
            const int x=origin.x,y=origin.y;
            sprite(animation.left?f.u+f.width:f.u,f.v,animation.left?f.u:f.u+f.width,f.v+f.height,screenLeft+screenPixels(x),screenPixels(y),screenLeft+screenPixels(x+f.width*unit),screenPixels(y+f.height*unit));
        }}
    }
    if (npcData20 && !outfitReady251[2] && outfit251::enabled(wear251,gameSettings.disabledOutfits,outfit251::Shoes) && frame >= 19 && frame <= 34 && !couple251) {
        const auto& base = pack.sprites[frame];
        const auto& s = npcData20->soles[frame - 19];
        if (s.w && base.width == 48 && base.height == 48) {
            const int dx = animation.left ? base.pivotX - s.x - s.w : int(s.x) - base.pivotX;
            const auto origin=animation18::spriteOrigin(kingX,foot,animation.left?base.width-base.pivotX:base.pivotX,base.pivotY,pcMotion);
            const int x = pcMotion?origin.x+(animation.left?base.width-s.x-s.w:s.x)*unit:kingX+dx*unit;
            const int y = pcMotion?origin.y+int(s.y)*unit:foot+(int(s.y)-base.pivotY)*unit;
            texture(npcData20->boots, GU_PSM_4444, 256, 64);
            extraFlush212();
            sprite(s.u+(animation.left?s.w:0),s.v,s.u+(animation.left?0:s.w),s.v+s.h,
                   screenLeft+screenPixels(x),screenPixels(y),
                   screenLeft+screenPixels(x+s.w*unit),screenPixels(y+s.h*unit));
        }
    }
    if(endingArt240&&ending232.active&&room==0&&pack.world.roomCount==43&&controls11::originalSprites(pack)){
        // Event order follows PC IL: Babe approach, cherub delivery, crown, couple, departure.
        // Positions and timings are adapted until the individual actor trace is captured.
        const unsigned t=ending232.age;
        const int king=player.x/unit+bodyWidth/(2*unit), fy=foot/unit;
        const auto actor=[&](unsigned cell,int x,int y,bool flip){const int u=int(cell%8)*32,v=int(cell/8)*32;
            sprite(u+(flip?32:0),v,u+(flip?0:32),v+32,screenLeft+screenPixels((x-16)*unit),screenPixels(y*unit),screenLeft+screenPixels((x+16)*unit),screenPixels((y+32)*unit));};
        const auto bindEnding=[&](const uint32_t* pixels){texture(reinterpret_cast<const uint16_t*>(pixels),GU_PSM_8888,256,128);extraFlush212();};
        bindEnding(endingAtlas240);sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);sceGuEnable(GU_BLEND);sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
        if(t<360){const int x=t<60?396:396+(king-396)*int(std::min(t-60,120u))/120;actor(t<60?0:1+(t/12)%6,x,fy-32,false);}
        else if(t<content240::Ending::flightStart||(!flyReady256[0]&&t<content240::Ending::flightEnd)){const unsigned cell=8+(t/12)%3;actor(cell,king,fy-32,false);
            for(unsigned i=0;i<3;++i)if(endingOutfitReady251[i]&&outfit251::enabled(wear251,gameSettings.disabledOutfits&~(1u<<outfit251::Crown),items251[i])){bindEnding(endingOutfit251[i]);actor(cell,king,fy-32,false);}}
        if(t>=content240::Ending::flightStart&&t<content240::Ending::flightEnd&&flyReady256[0]){
            // Reference-measured normal / alternate / normal flight cycles.
            // Camera-space actor anchor is independent of the background camera;
            // pre-flight choreography and background scroll remain provisional.
            const auto cell=cinematic257::cellAt(t-content240::Ending::flightStart);
            const int u=int(cell.u),v=int(cell.v);
            const int x=cinematic257::actorXQ8-32*unit;
            const int y=cinematic257::actorYQ8-(64*unit*2+1)/3;
            const auto fly=[&](unsigned i){bindEnding(flyArt256[i]);sprite(u,v,u+64,v+64,screenLeft+screenPixels(x),screenPixels(y),screenLeft+screenPixels(x+64*unit),screenPixels(y+64*unit));};
            fly(0);for(unsigned i=0;i<3;++i)if(flyReady256[i+1]&&outfit251::enabled(wear251,gameSettings.disabledOutfits&~(1u<<outfit251::Crown),items251[i]))fly(i+1);
        }
        if(t>=180&&t<360){bindEnding(endingAtlas240);int x=480-(480-king)*int(std::min(t-180,90u))/90;if(t>=300)x=king+(480-king)*int(t-300)/60;actor(t<300?16+(t/2)%2:18+(t/2)%2,x,fy-90,false);}

    }
    ambient13(pack,screen,animation.sceneTick,flags);
    drawSpecial15(pack,player,screen,inventory,false);
    if(front){
        const unsigned skip=(perfMode212&8)?empty230.mask[1]:0;
        drawRoom(vramPage212(2,front,skip),GU_PSM_4444,skip);
    }
    if(!auditHideScrollFront)drawScroll19(true,animation.sceneTick);
    drawSpecial15(pack,player,screen,inventory,true);
    if (weatherData20) drawWeather20(screen, animation.sceneTick, true);
    else weather13(pack,screen,animation.sceneTick);
    if(perfMode212&2)sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuScissor(0, 0, 480, screenHeight);
}

