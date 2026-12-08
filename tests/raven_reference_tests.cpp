#include "raven.hpp"
#include "gameplay_feedback.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 using namespace raven210;
 for(unsigned i=0;i<dialogue20::ravenCount;++i){
  auto t=tracks[i];dialogue20::Perch p{uint16_t(t.screen),240,320,0,0,uint16_t(i%2)};
  Flight f;f.begin(i,p);uint32_t flags=(i+1)<<26;
  CHECK(f.visible(t.screen,flags));CHECK(!f.visible(t.screen+1,flags));CHECK(f.visible(t.screen,flags|dialogue20::goldRing)==(i==dialogue20::ravenCount-1));
  CHECK(f.x==216&&f.y==304&&centeredTop(p.y,32)==304);
  CHECK(f.offset().x==0&&f.offset().y==0);CHECK(f.u()==0);
  for(int j=0;j<3;++j)f.tick(t.screen,flags);CHECK(f.u()==48);CHECK(f.v()==t.row);
  for(int j=0;j<120;++j)f.tick(t.screen,flags);CHECK(f.stage==-1);
  f.begin(i,p);f.tick(t.screen+1,flags);CHECK(f.stage==-1);
 }
 static feedback10::Trace tr;platformer::Player p;tr.begin();
 for(unsigned i=0;i<tr.rows.size();++i)tr.add(p,{});
 CHECK(!tr.truncated);tr.add(p,{});CHECK(tr.truncated&&tr.n==tr.rows.size());
 tr.finish();CHECK(tr.status==3);std::remove("jk-physics10.csv");
 tr.begin();CHECK(!tr.truncated&&tr.n==0);tr.add(p,{});tr.finish();CHECK(tr.status==1);std::remove("jk-physics10.csv");
}
