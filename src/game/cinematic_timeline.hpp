#pragma once
#include <cstdint>

namespace cinematic257 {
// Main Babe reference, observed in the PC normal-ending trace.
// The original animation nodes specify 0.2 seconds per cell at 60 Hz.
// Absolute observed update indices are relative to normal-ending start.
// The draw trace starts each new animation one tick before a full 12-tick interval.
constexpr unsigned firstFlight=1523, secondFlight=1736, returnFlight=1856;
constexpr unsigned frameTicks=12, atlasCell=64;
constexpr unsigned firstPhaseTicks=secondFlight-firstFlight;
constexpr unsigned secondPhaseTicks=returnFlight-secondFlight;

enum class FlightPose : uint8_t { Normal, Alternate };
struct FlightCell { unsigned u,v; };
constexpr FlightPose poseAt(unsigned age){
    return age>=firstPhaseTicks && age<firstPhaseTicks+secondPhaseTicks
        ? FlightPose::Alternate : FlightPose::Normal;
}
// Sample the original local flight phase, not the provisional PSP ending age.
// The first draw is recorded after the state has already advanced one tick.
constexpr FlightCell cellAt(unsigned age){
    const auto pose=poseAt(age);
    const unsigned phaseStart=pose==FlightPose::Alternate?firstPhaseTicks:
        age>=firstPhaseTicks+secondPhaseTicks?firstPhaseTicks+secondPhaseTicks:0;
    return {(((age-phaseStart+1)/frameTicks)%3)*atlasCell,
            pose==FlightPose::Alternate?atlasCell:0u};
}
constexpr unsigned normalSourceRow=160,alternateSourceRow=224;
// The observed actor anchor remains fixed in camera space during flight;
// moving it using the independent cherub escape physics is not equivalent.
constexpr int actorXQ8=62933, actorYQ8=51243;
constexpr float pivotX=0.5f,pivotY=2.0f/3.0f;
constexpr int initialPanX=-96,initialPanY=96;
constexpr float initialPanSpeed=0.5f;

// Measured camera-space translation relative to the first recorded sample.
// Q8 source pixels. Linear segments verified against 5338 observed samples.
// This is a reference curve, not a substitute for the missing extended scene.
struct CameraKey { unsigned tick; int32_t x,y; };
inline constexpr CameraKey cameraKeys[]={
 {3,0,0},{274,-24528,24528},{1386,-24528,24528},
 {1400,-35280,24528},{1434,-35280,24528},{1502,-96208,24528},
 {1503,-97552,24400},{1521,-105616,22096},{1522,-106512,21840},
 {2035,-336336,-43824}
};
struct CameraOffset { int32_t x,y; };
constexpr CameraOffset cameraAt(unsigned t){
 if(t<=cameraKeys[0].tick)return {0,0};
 for(unsigned i=1;i<sizeof(cameraKeys)/sizeof(cameraKeys[0]);++i){
  const auto a=cameraKeys[i-1],b=cameraKeys[i];
  if(t<=b.tick){const auto dt=int32_t(t-a.tick),span=int32_t(b.tick-a.tick);
   return {a.x+(b.x-a.x)*dt/span,a.y+(b.y-a.y)*dt/span};}
 }
 return {-336336,-43824};
}
}
