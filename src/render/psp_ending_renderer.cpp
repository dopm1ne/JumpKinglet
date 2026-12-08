#include "psp_ending_renderer.hpp"
#include "psp_viewport.hpp"
#include "gu_sprite_batch.hpp"
#include "asset_pack.hpp"
#include "cinematic_scene.hpp"
#include "cinematic_timeline.hpp"
#include <pspgu.h>

namespace psp_ending {
// Shared GU rendering for the isolated preview and opt-in playable ending.
// Caller has started the GU list. Sidecars remain immutable until GE completion.
Result draw(const Scene& scene,const TextureOps& ops){
    const auto* page=scene.page;const auto* front=scene.front;
    const auto* actorData=scene.actor;const auto* skyData=scene.sky;
    const auto* wearData=scene.wearData;
    const unsigned t=scene.tick,wear=scene.wearMask;
    const auto texture=ops.bind;
    const auto extraFlush212=ops.flush;
    Result result{};
    using namespace assets;
    using namespace platformer;
    using namespace psp_viewport;
    using gu::sprite;
    using gu::SpriteBatch;
    const auto offset=cinematic257::cameraAt(t);
    sceGuScissor(screenLeft,0,roomScreenWidth,screenHeight);
    sceGuEnable(GU_TEXTURE_2D);sceGuTexFilter(GU_NEAREST,GU_NEAREST);
    sceGuTexWrap(GU_CLAMP,GU_CLAMP);sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGB);
    bool alphaEnabled=false;
    const auto enableAlpha=[&](){
        if(alphaEnabled)return;
        sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);
        sceGuEnable(GU_BLEND);
        sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
        alphaEnabled=true;
    };
    auto drawLayer=[&](const uint16_t* data,int format,int dx,int dy){
        for(int i=0;i<2;++i){
            const int y0=i?pageTop:0,y1=i?roomHeight:pageTop;
            if(!cinematic257::clipScene({0,y0*unit,roomWidth*unit,(y1-y0)*unit},dx,dy).visible)continue;
            texture(data+(i?pageWidth*pageTop:0),format,pageWidth,i?pageBottom:pageTop);
            sprite(0,0,roomWidth,y1-y0,screenLeft+screenPixels(dx),
                screenPixels(y0*unit+dy),screenLeft+screenPixels(roomWidth*unit+dx),
                screenPixels(y1*unit+dy));
        }
    };
    const auto residentPage=[&](unsigned i,const uint16_t* src){return scene.resident?scene.resident->get(i,src):src;};
    if(skyData){
        drawLayer(residentPage(0,skyData->background),GU_PSM_5650,0,0);
        enableAlpha();
        drawLayer(residentPage(1,skyData->midground),GU_PSM_4444,offset.x,offset.y);
    }else drawLayer(page,GU_PSM_5650,offset.x,offset.y);

    if(actorData&&t>=cinematic257::preview::firstTick&&t-cinematic257::preview::firstTick<cinematic257::preview::frameCount){
        using namespace cinematic257::preview;
        const auto frame=t-firstTick;
        enableAlpha();
        const auto bindBase=[&](){
            texture(reinterpret_cast<const uint16_t*>(actorData->atlas),GU_PSM_8888,width,height);
            extraFlush212();
        };
        const unsigned begin=actorData->offset[frame],end=actorData->offset[frame+1];
        bindBase();
        if(!wear||!wearData){
            SpriteBatch batch(int(end-begin));
            for(unsigned i=begin;i<end;++i){
                const auto& d=actorData->draw[i];const auto& p=actorData->pose[d.pose];
                const int x=int(d.xQ4)*16,y=int(d.yQ4)*16;
                batch.add(p.u,p.v,p.u+p.w,p.v+p.h,screenLeft+screenPixels(x),screenPixels(y),
                    screenLeft+screenPixels(x+int(p.w)*unit),screenPixels(y+int(p.h)*unit));
                ++result.actors;
            }
            batch.draw();
        }else{
            // Only captured EndingKing base draws have overlay flags. Preserve
            // original draw order, including crown and other actors.
            for(unsigned i=begin;i<end;++i){
                const auto& d=actorData->draw[i];const auto& p=actorData->pose[d.pose];
                const int x=int(d.xQ4)*16,y=int(d.yQ4)*16;
                sprite(p.u,p.v,p.u+p.w,p.v+p.h,screenLeft+screenPixels(x),screenPixels(y),
                    screenLeft+screenPixels(x+int(p.w)*unit),screenPixels(y+int(p.h)*unit));
                ++result.actors;
                const unsigned layers=cinematic_wear::layers(wear,wearData->flags[i]);
                if(!layers)continue;
                texture(reinterpret_cast<const uint16_t*>(wearData->atlas),GU_PSM_8888,
                        cinematic_wear::width,cinematic_wear::height);
                extraFlush212();
                for(unsigned j=0;j<2;++j)if(layers&(1u<<j)){
                    const auto& q=wearData->pose[j][d.pose];
                    const int ox=x+int(q.dx)*unit,oy=y+int(q.dy)*unit;
                    sprite(q.u,q.v,q.u+q.w,q.v+q.h,screenLeft+screenPixels(ox),screenPixels(oy),
                        screenLeft+screenPixels(ox+int(q.w)*unit),screenPixels(oy+int(q.h)*unit));
                    ++result.wear[j];
                }
                if(i+1<end)bindBase();
            }
        }
    }
    if(front){enableAlpha();
        drawLayer(residentPage(2,front),GU_PSM_4444,offset.x,offset.y);}
    sceGuDisable(GU_BLEND);sceGuDisable(GU_TEXTURE_2D);sceGuScissor(0,0,480,screenHeight);
    return result;
}

} // namespace psp_ending
