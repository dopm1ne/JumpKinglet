#include "profile_store.hpp"
#include "settings.hpp"
#include "game_session.hpp"
#include "control_profile.hpp"
#include "special_surfaces.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"failure %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){char tmp[]="/tmp/jk256-profiles-XXXXXX";CHECK(mkdtemp(tmp)&&chdir(tmp)==0);using namespace platformer;auto w=demoWorld();Player spawn{},p=spawn;session09::Stats s{};
 session10::Store old,profile[3];CHECK(!old.load(81,w,spawn,p,s));s.ticks=17;CHECK(old.save(w,p,s));
 char path0[96];old.path(path0,sizeof(path0),old.slot);
 for(int i=0;i<3;++i){p=spawn;s={};bool found=profile[i].load(81,w,spawn,p,s,i);CHECK(found==(i==0));if(i==0)CHECK(s.ticks==17);s.ticks=100+i;s.inventory=1u<<i;p.y-=unit*(i+1);p.grounded=false;CHECK(profile[i].save(w,p,s));}
 for(int i=0;i<3;++i){session10::Store probe;Player out=spawn;session09::Stats st;CHECK(probe.load(81,w,spawn,out,st,i));CHECK(st.ticks==100u+unsigned(i));CHECK(st.inventory==(1u<<i));CHECK(out.y==spawn.y-unit*(i+1));char name[96];probe.path(name,sizeof(name),probe.slot);CHECK(i==0||std::strcmp(name,path0));}
 // Damage slot 2: slot 1 and slot 3 must remain untouched.
 char bad[96];profile[1].path(bad,sizeof(bad),profile[1].slot);CHECK(truncate(bad,1)==0);session10::Store broken;CHECK(!broken.load(81,w,spawn,p,s,1)&&broken.blocked);CHECK(!broken.save(w,p,s));for(int i:{0,2}){session10::Store probe;CHECK(probe.load(81,w,spawn,p,s,i)&&s.ticks==100u+unsigned(i));}
 game_settings::Config cfg;game_settings::Store opts;cfg.profile=2;cfg.progress=ui20::Progress::Screen;cfg.spanish=true;CHECK(opts.save(cfg));game_settings::Config read;game_settings::Store reader;CHECK(reader.load(read)&&read.profile==2&&read.progress==ui20::Progress::Screen&&read.spanish);char c[32];reader.path(c,reader.slot);unlink(c);
 controls11::LocationIntro location;location.tick(1,true);CHECK(!location.text());location.tick(2,true);CHECK(location.text());for(int i=0;i<120;++i)location.tick(2,true);CHECK(location.textAt(2)&&location.opacity()==255);location.tick(3,true);CHECK(!location.text());location.tick(2,true);CHECK(!location.text());location.tick(6,true);CHECK(std::strcmp(location.text(),"Colossal Drain")==0);location.tick(5,true);CHECK(!location.text());
 static special15::Data art{};art.magic=0x1515;art.count=1;auto& e=art.entries[0];e.screen=1;e.w=14;e.h=6;e.kind=1;e.count=1;e.bit=0;e.rect[0]={int16_t(spawn.x/unit),int16_t((spawn.y% (roomHeight*unit))/unit),24,24};CHECK(special15::valid(art));CHECK(special15::discover(art,spawn,1,0)==1);CHECK(special15::discover(art,spawn,2,0)==0);e.bit=9;CHECK(!special15::valid(art));
 // The legacy slot picker is intentionally redirected to Main; storage isolation remains tested above.
 experience13::Menu m;m.slotBack=m.Pause;m.go(m.Slots);CHECK(m.page==m.Main);CHECK(m.entries()==5);CHECK(!m.pauseBackdrop());m.move(-1);CHECK(m.selected==4);m.move(1);CHECK(m.selected==0);m.go(m.Options);CHECK(m.entries()==5);
 for(auto& store:profile)for(int i=0;i<2;++i){char n[96];store.path(n,sizeof(n),i);unlink(n);}
 puts("Legacy slot preserved; 3 independent saves, corruption isolation, persisted options and room labels OK");return 0;}
