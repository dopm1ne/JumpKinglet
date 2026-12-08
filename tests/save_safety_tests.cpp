#include "profile_store.hpp"
#include "settings.hpp"
#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <string>
#include <sys/resource.h>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"failed %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){using namespace platformer;auto w=demoWorld();Player spawn{},p=spawn;session09::Stats stats{};session10::Store store;
 CHECK(!store.load(77,w,spawn,p,stats)&&!store.blocked);CHECK(validBody(w,spawn));stats.ticks=10;CHECK(store.save(w,p,stats));
 p.grounded=false;p.y-=4*unit;p.vy=2*unit;stats.ticks=20;CHECK(store.save(w,p,stats));
 session10::Store latest;Player out=spawn;session09::Stats loaded{};CHECK(latest.load(77,w,spawn,out,loaded)&&loaded.ticks==20&&out.y==p.y&&out.vy==p.vy&&!out.grounded);
 char path[96];latest.path(path,sizeof(path),latest.slot);CHECK(truncate(path,7)==0);session10::Store recovered;CHECK(recovered.load(77,w,spawn,out,loaded)&&recovered.recovered&&loaded.ticks==10);
 recovered.path(path,sizeof(path),recovered.slot);CHECK(truncate(path,9)==0);session10::Store blocked;CHECK(!blocked.load(77,w,spawn,out,loaded)&&blocked.blocked);CHECK(!blocked.save(w,spawn,stats));
 for(int i=0;i<2;++i){blocked.path(path,sizeof(path),i);auto fd=open(path,O_RDONLY);CHECK(fd>=0);CHECK(lseek(fd,0,SEEK_END)<17*4);close(fd);unlink(path);}
 session10::Store partial;
 CHECK(!partial.load(78,w,spawn,out,loaded));
 stats.ticks=10;
 CHECK(partial.save(w,spawn,stats));
 // Force a partial write to the inactive copy without touching real saves or storage.
 struct rlimit original{};
 CHECK(getrlimit(RLIMIT_FSIZE,&original)==0);
 const struct rlimit limited{7,original.rlim_max};
 const auto oldSignal=std::signal(SIGXFSZ,SIG_IGN);
 CHECK(oldSignal!=SIG_ERR&&setrlimit(RLIMIT_FSIZE,&limited)==0);
 stats.ticks=20;
 const bool wrote=partial.save(w,spawn,stats);
 CHECK(setrlimit(RLIMIT_FSIZE,&original)==0&&std::signal(SIGXFSZ,oldSignal)!=SIG_ERR);
 CHECK(!wrote);
 session10::Store repaired;
 CHECK(repaired.load(78,w,spawn,out,loaded)&&repaired.recovered&&loaded.ticks==10);
 repaired.path(path,sizeof(path),1);
 const std::string damagedPath=std::string(path)+".damaged";
 unlink(damagedPath.c_str());
 CHECK(repaired.save(w,spawn,stats));
 const int preserved=open(damagedPath.c_str(),O_RDONLY);
 CHECK(preserved>=0&&lseek(preserved,0,SEEK_END)==7&&close(preserved)==0);
 CHECK(truncate(path,3)==0);
 CHECK(repaired.load(78,w,spawn,out,loaded)&&repaired.recovered&&loaded.ticks==10);
 CHECK(!repaired.save(w,spawn,stats));
 CHECK(unlink(path)==0&&unlink(damagedPath.c_str())==0);
 repaired.path(path,sizeof(path),0);CHECK(unlink(path)==0);

 game_settings::Config cfg;game_settings::Store opts;
 { game_settings::Config dual;
   constexpr unsigned b[]={1,2,4,8};
   constexpr unsigned shoulder=16;
   CHECK(!dual.dualJump&&dual.mapButtons(2,b)==2);
   dual.adjustControl(0,-2);
   CHECK(dual.dualJump&&!dual.circleJump&&dual.displayedFace(1)==3);
   CHECK(dual.mapButtons(1,b)==1&&dual.mapButtons(2,b)==1&&dual.mapButtons(3,b)==1);
   CHECK(dual.mapButtons(8,b)==2&&dual.mapButtons(4,b)==4);
   CHECK(dual.mapButtons(8|shoulder,b,true)==(8|shoulder));
   CHECK(dual.mapButtons(2|shoulder,b)==(1|shoulder));
   CHECK(dual.mapButtons(0,b)==0);
   dual.adjustControl(1,1);CHECK(dual.dualJump);
   CHECK(opts.save(dual));game_settings::Config loaded;game_settings::Store reader;
   CHECK(reader.load(loaded)&&loaded.dualJump);
   dual.adjustControl(0,1);CHECK(dual.dualJump&&dual.circleJump&&dual.displayedFace(1)==1);
   for(unsigned raw=0;raw<16;++raw){
    const unsigned normal=dual.mapButtons(raw,b);
    CHECK(bool(normal&1)==bool(raw&9)&&bool(normal&2)==bool(raw&2)&&bool(normal&4)==bool(raw&4)&&!(normal&8));
    const unsigned practice=dual.mapButtons(raw,b,false,true);
    CHECK(practice==raw);
   }
   CHECK(opts.save(dual));CHECK(reader.load(loaded)&&loaded.dualJump&&loaded.circleJump);
   dual.adjustControl(0,1);CHECK(!dual.dualJump&&!dual.circleJump&&dual.face[0]==0);
   CHECK(opts.save(dual));CHECK(reader.load(loaded)&&!loaded.dualJump);
   dual.adjustControl(0,-1);dual.resetControls();
   CHECK(!dual.dualJump&&!dual.circleJump&&dual.face[0]==0&&dual.face[1]==1);
 }
 { game_settings::Config remap;
   const auto original=remap.face;
   remap.remap(-1,1);remap.remap(4,1);CHECK(remap.face==original);
   remap.remap(0,-9);CHECK(remap.face[0]==3&&remap.face[3]==0);
   remap.remap(0,9);CHECK(remap.face==original);
 }cfg.music=30;cfg.battery=false;cfg.remap(0,1);CHECK(cfg.face[0]==1&&cfg.face[1]==0);CHECK(opts.save(cfg));cfg.music=90;CHECK(opts.save(cfg));game_settings::Store read;game_settings::Config result;CHECK(read.load(result)&&result.music==90&&result.face[0]==1&&!result.battery);char optionPath[32];read.path(optionPath,read.slot);CHECK(truncate(optionPath,2)==0);CHECK(read.load(result)&&result.music==30);
 CHECK(read.save(result));
 CHECK(unlink((std::string(optionPath)+".damaged").c_str())==0);
 read.path(optionPath,0);CHECK(truncate(optionPath,3)==0);
 read.path(optionPath,1);CHECK(truncate(optionPath,5)==0);
 CHECK(!read.load(result)&&read.blocked()&&!read.save(result));
 for(int i=0;i<2;++i){read.path(optionPath,i);CHECK(unlink(optionPath)==0);}
 return 0;
}
