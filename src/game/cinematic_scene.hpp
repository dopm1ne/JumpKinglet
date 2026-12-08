#pragma once
#include <cstdint>
namespace cinematic257 {
// Geometry-only helper. Rectangles and camera offset use original source Q8.
// Camera offset is additive, not the absolute camera world position.
// The caller must establish the scene origin from independent evidence.
struct SceneRect { int32_t x,y,w,h; };
struct SceneClip { SceneRect dst,src; bool visible; };
constexpr SceneClip clipScene(SceneRect world, int32_t cameraX,int32_t cameraY,
                              int32_t viewportW=480*256,int32_t viewportH=360*256){
    if(world.w<=0||world.h<=0||viewportW<=0||viewportH<=0)return {};
    const int64_t x=int64_t(world.x)+cameraX,y=int64_t(world.y)+cameraY;
    const int64_t right=x+world.w,bottom=y+world.h;
    const int64_t l=x<0?0:x,t=y<0?0:y,r=right>viewportW?viewportW:right,b=bottom>viewportH?viewportH:bottom;
    if(l>=r||t>=b)return {};
    const int32_t w=int32_t(r-l),h=int32_t(b-t);
    return {{int32_t(l),int32_t(t),w,h},{int32_t(l-x),int32_t(t-y),w,h},true};
}
namespace scene_test {
constexpr auto full=clipScene({0,0,480*256,360*256},0,0);
static_assert(full.visible&&full.dst.w==480*256&&full.src.x==0);
constexpr auto left=clipScene({0,0,480*256,360*256},-96*256,96*256);
static_assert(left.visible&&left.dst.x==0&&left.dst.y==96*256&&left.src.x==96*256&&left.dst.w==384*256&&left.dst.h==264*256);
constexpr auto right=clipScene({480*256,0,480*256,360*256},-96*256,0);
static_assert(right.visible&&right.dst.x==384*256&&right.dst.w==96*256&&right.src.x==0);
constexpr auto fractional=clipScene({0,0,480*256,360*256},-1,-1);
static_assert(fractional.visible&&fractional.src.x==1&&fractional.src.y==1&&fractional.dst.w==480*256-1);
static_assert(!clipScene({0,0,480*256,360*256},-480*256,0).visible);
static_assert(!clipScene({0,0,0,360*256},0,0).visible);
static_assert(!clipScene({0,0,480*256,360*256},INT32_MIN,INT32_MIN).visible);
}
} // namespace cinematic257
