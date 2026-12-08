#pragma once
#include "campaign_content.hpp"
namespace polish256 {
inline bool completed(const session09::Stats& s){return (s.awards&(dialogue20::completed|perf232::victoryFlag))==(dialogue20::completed|perf232::victoryFlag)&&s.best==100;}
inline bool resumable(bool loaded,const session09::Stats& s){return loaded&&!completed(s);}
enum class MainAction { Blocked, StartNew, Resume };
inline MainAction mainAction(bool active,const session09::Stats& s,bool blocked){return blocked?MainAction::Blocked:resumable(active,s)?MainAction::Resume:MainAction::StartNew;}
// Original cherub flight: acceleration every four ticks, position += velocity/4.
struct Flight {float x=0,y=0,vx=0,vy=-0.1f;unsigned tick=0;void step(){if(++tick%4==0){vx+=0.5f;vy*=1.2f;}x+=vx/4;y+=vy/4;}};
inline unsigned flyingFrame(unsigned age){return (age/2)%3;}
}
