#include "simulation.hpp"
#include "asset_pack.hpp"
#include "adpcm_decoder.hpp"
#include "terrain_loader.hpp"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstring>
#include <fstream>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::exit(1);}}while(0)
using namespace platformer;
static constexpr uint64_t full=(uint64_t(1)<<60)-1;
static Terrain12 terrain;
static std::array<uint64_t,64*45> masks{};
static bool same(const Player&a,const Player&b){return a.x==b.x&&a.y==b.y&&a.vx==b.vx&&a.vy==b.vy&&a.charge==b.charge&&a.recovery==b.recovery&&a.grounded==b.grounded;}
int main(int argc,char**argv){
 World w{masks.data(),43,{358,66,2560,2560,12,36,896,0,1,62,128}};w.controlProfile11=true;masks[43*45-2]=masks[43*45-1]=full;Player a{};a.x=200*unit;a.y=12*unit;a.grounded=false;Player b=a;int transitions=0,previous=roomOf(a),ticks=0;
 while(!a.grounded&&ticks<2000){step(a,{},w);step(b,{},w);CHECK(same(a,b));CHECK(a.vy<=w.physics.terminal);int room=roomOf(a);CHECK(room-previous<=1&&room>=previous);transitions+=room-previous;previous=room;++ticks;}
 CHECK(a.grounded&&a.recovery==31&&transitions==42&&validBody(w,a));std::printf("Continuous drop: %d rooms crossed, %d ticks, recovery %d\n",transitions,ticks,a.recovery);
 w.roomCount=1;masks.fill(0);masks[43]=masks[44]=full;terrain.rows[Terrain12::Solid][43]=terrain.rows[Terrain12::Solid][44]=full;w.terrain12=&terrain;Player base{};base.x=200*unit;base.y=344*unit-bodyHeight;base.grounded=true;a=b=base;World legacy=w;legacy.terrain12=nullptr;
 for(int i=0;i<1000;++i){Input in{bool(i%11<3),bool(i%11>=8),bool(i%63<40)};w.tick12=i;step(a,in,w);step(b,in,legacy);CHECK(same(a,b));}puts("1000-tick replay equals old profile on normal terrain");
 terrain.rows[Terrain12::Snow][43]=full;a=base;step(a,{false,true,false},w);CHECK(a.x==base.x);for(int i=0;i<6;++i)step(a,{false,false,true},w);step(a,{},w);CHECK(a.grounded&&a.charge==0);for(int i=0;i<7;++i)step(a,{false,false,true},w);step(a,{},w);CHECK(!a.grounded);terrain.rows[Terrain12::Snow][43]=0;
 terrain.rows[Terrain12::Ice][43]=full;a=base;for(int i=0;i<10;++i)step(a,{false,true,false},w);int x=a.x;step(a,{},w);CHECK(a.x>x);w.controlProfile11=true;a=base;for(int i=1;i<=14;++i){step(a,{false,true,false},w);CHECK(a.vx==25*i);}for(int i=0;i<14;++i){int old=a.vx;int before=a.x;step(a,{},w);CHECK(a.x-before==old&&a.vx==std::max(0,old-26));}a=base;for(int i=0;i<30;++i)step(a,{false,true,false},w);CHECK(a.vx==referenceWalk-26);x=a.x;step(a,{false,true,false},w);CHECK(a.x-x==referenceWalk);terrain.rows[Terrain12::Ice][43]=0;
 terrain.rows[Terrain12::Snow][43]=full;terrain.windRoom[0]=true;a=base;w.tick12=150;step(a,{false,true,false},w);CHECK(a.x==base.x);terrain.rows[Terrain12::Snow][43]=0;terrain.windRoom[0]=false;w.controlProfile11=false;
 terrain.windRoom[0]=true;a=base;a.grounded=false;a.y-=30*unit;w.tick12=150;step(a,{},w);CHECK(a.x>base.x);a=base;a.grounded=false;a.y-=30*unit;w.tick12=450;step(a,{},w);CHECK(a.x<base.x);terrain.windRoom[0]=false;
 terrain.rows[Terrain12::FloorRise][35]=uint64_t(1)<<27;a=base;a.x=215*unit;a.y=245*unit;a.vy=10*unit;a.grounded=false;for(int i=0;i<10&&!a.grounded;++i)step(a,{},w);CHECK(a.grounded&&validBody(w,a)&&a.y<base.y);puts("snow, ice, wind and slope contacts passed");
 uint8_t block[adpcm12::blockBytes]{};int16_t decoded[adpcm12::frames*2];CHECK(adpcm12::decode(block,decoded));block[2]=89;CHECK(!adpcm12::decode(block,decoded));
 if(argc==2){std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});auto read=[](void* p,uint32_t off,void* out,size_t n){auto& b=*static_cast<std::vector<uint8_t>*>(p);if(off>b.size()||n>b.size()-off)return false;std::memcpy(out,b.data()+off,n);return true;};static assets::Pack pack;CHECK(pack.load({&bytes,read,uint32_t(bytes.size())}));static std::array<uint16_t,assets::pagePixels> bg,fg;for(int i=0;i<pack.world.roomCount;++i)CHECK(pack.readRoom12(i,bg.data(),fg.data()));CHECK(terrain_loader12::load(4,pack.world,pack.spawn,terrain));CHECK(pack.world.terrain12&&validBody(pack.world,pack.spawn));std::printf("Real %d-room pack: all page reads and terrain sidecar passed\n",pack.world.roomCount);}
}
