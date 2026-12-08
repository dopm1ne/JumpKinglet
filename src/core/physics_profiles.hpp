#pragma once
#include <algorithm>
#include <cstdint>
namespace physics250 {
constexpr unsigned recoveryTicks=30;
constexpr int waitForInput=1; // recovery stores 30 timer ticks plus this latch
constexpr uint8_t push(uint8_t history,int direction){return uint8_t((history<<2)|(direction<0?1:direction>0?2:0));}
constexpr int releaseDirection(uint8_t history,int current){if(current)return current;for(int i=0;i<3;++i,history>>=2){int d=history&3;if(d)return d==1?-1:1;}return 0;}
constexpr int snowLaunch(int held,int regular){return held<7?0:held<10?671:regular;} // 0.3 * 8.742857 * 256 rounded
constexpr int launchX(int prior,int direction,int speed){return std::clamp(prior+direction*speed,-speed,speed);}
}
