#include "gameplay_presentation.hpp"
#include "control_profile.hpp"
#include "run_statistics.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"failure %d: %s\n",__LINE__,#v);std::exit(1);}}while(0)
int main(){using namespace platformer;auto w=demoWorld();Player p;p.x=200*unit;p.y=800*unit;const int x=p.x,y=p.y;session09::fly(p,w,0,0,false,false);CHECK(p.x==x&&p.y==y);CHECK(polish17::endFlight(p,w)&&p.x==x&&p.y==y&&!p.grounded);p.y=(2*roomHeight+43*8)*unit-3*unit;CHECK(!validBody(w,p));CHECK(polish17::endFlight(p,w)&&validBody(w,p)&&p.y<(2*roomHeight+43*8)*unit);Player q=p;CHECK(polish17::endFlight(q,w)&&q.x==p.x&&q.y==p.y);controls11::LocationIntro loc;loc.tick(2,true);CHECK(loc.textAt(2)&&!loc.textAt(3)&&loc.opacity()>0&&loc.opacity()<255);for(int i=0;i<120;++i)loc.tick(2,true);CHECK(loc.textAt(2)&&loc.opacity()==255);loc.tick(3,true);CHECK(!loc.text()&&loc.opacity()==0);loc.tick(2,true);CHECK(!loc.textAt(2));loc.tick(6,true);CHECK(loc.textAt(6)&&!loc.textAt(2));loc.tick(3,true);CHECK(!loc.text());puts("flight and stationary room-scoped title pass");}
