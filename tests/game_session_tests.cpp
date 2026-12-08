#include "game_session.hpp"
#include <cstdio>
int main(){using namespace platformer;using namespace experience13;
  Player p;session09::Stats s{200,7,3,20,5};const Player original=p;Practice practice;Player spawn=p;spawn.x+=unit;practice.enter(p,s,spawn);if(!practice.active||p.x!=spawn.x||s.ticks!=0)return 1;practice.setMark(p,s);p.x+=12;practice.restore(p,s);if(p.x!=spawn.x)return 2;practice.leave(p,s);if(practice.active||p.x!=original.x||s.awards!=5||s.ticks!=200)return 3;
  Replay r;r.begin(p,s);Player expected=p;auto world=demoWorld();for(int i=0;i<4000;i++){Input in{i%150<40,i%150>90,i%75<35};r.add(in);step(expected,in,world);}r.stop();if(r.count>=4000||r.ticks!=4000||!r.play(p,s))return 4;Input i;int n=0;while(r.next(i)){step(p,i,world);++n;}if(n!=4000||p.x!=expected.x||p.y!=expected.y||p.vx!=expected.vx||p.vy!=expected.vy||p.recovery!=expected.recovery)return 5;
  Battery b;if(b.check(9,false)||!b.check(8,false)||b.check(7,false)||b.check(7,true)||!b.check(7,false))return 6;
  Menu m;m.go(Menu::Main);m.move(-1);if(m.selected!=4)return 7;m.move(1);if(m.selected!=0)return 8;
  std::printf("Replay %u ticks -> %zu bytes; isolated practice and battery latch pass\n",r.ticks,r.count);return 0;}
