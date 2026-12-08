#include "developer_panel.hpp"
#include "reference_replay.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"failed: %s line %d\n",#x,__LINE__);return 1;}}while(0)
int main(int argc,char**argv){using namespace platformer;
 CHECK(dev255::wrap(-1,43)==42);CHECK(dev255::wrap(43,43)==0);CHECK(dev255::wrap(4,0)==0);
 const auto& w=demoWorld();Player p{};CHECK(dev255::supported(w,1,240,260,p));CHECK(validSpawn(w,p.x/unit,p.y/unit));CHECK(dev255::screen(w,p)==1);CHECK(p.grounded&&p.vx==0&&p.recovery==0);
 const auto old=p;CHECK(!dev255::supported(w,0,240,260,p));CHECK(p.x==old.x&&p.y==old.y);CHECK(!dev255::supported(w,1,240,260,p,[](int,int){return false;}));
 CHECK(!dev255::drop(w,p,1000));CHECK(p.x==old.x&&p.y==old.y);CHECK(dev255::releaseFlight(w,p));CHECK(validBody(w,p));
 p=old;bool dropped=false;for(int h=16;h<200&&!dropped;h+=16)dropped=dev255::drop(w,p,h);CHECK(dropped&&!p.grounded&&validBody(w,p));
 if(argc==2){FILE* f=std::fopen(argv[1],"rb");CHECK(f);static Terrain12 t;replay253::Header header{};CHECK(replay253::header(f,header,t));std::fclose(f);World ref{t.rows[0].data(),43};ref.terrain12=&t;ref.parity253=true;ref.slopeFidelity022=true;for(int s=1;s<=43;++s){CHECK(dev255::supported(ref,s,240,260,p));CHECK(dev255::inRoom(ref,p,s));CHECK(validBody(ref,p));CHECK(validSpawn(ref,p.x/unit,p.y/unit));std::printf("screen %02d: x=%d y=%d supported\n",s,p.x/unit,p.y/unit);}CHECK(dev255::supported(ref,43,345,260,p,[](int x,int){return x>=327;}));}
 std::puts("developer checks passed");return 0;
}
