#pragma once
#include "run_statistics.hpp"
#include <cerrno>
#include <cstring>
namespace terrain_loader12 {
inline bool exact(int fd,void* dst,size_t n){auto* out=static_cast<unsigned char*>(dst);while(n){auto got=read(fd,out,n);if(got<0&&errno==EINTR)continue;if(got<=0)return false;out+=got;n-=size_t(got);}return true;}
inline bool load(int campaign,platformer::World& w,const platformer::Player& spawn,platformer::Terrain12& t){
    w.terrain12=nullptr;if(campaign<1||w.roomCount<1||w.roomCount>64)return false;
    char path[64];std::snprintf(path,sizeof(path),"data/campaign-%d.terrain12",campaign);int fd=open(path,O_RDONLY);if(fd<0)return false;
    uint32_t header[5]{};bool ok=exact(fd,header,sizeof(header))&&header[0]==0x31544b4a&&header[1]==unsigned(w.roomCount)&&header[2]==session09::fingerprint(w,spawn)&&header[3]==platformer::Terrain12::Count;
    uint32_t hash=2166136261u;const int n=w.roomCount*platformer::roomRows;constexpr uint64_t valid=(uint64_t(1)<<60)-1;t.windRoom.fill(false);
    for(int k=0;ok&&k<platformer::Terrain12::Count;++k){ok=exact(fd,t.rows[k].data(),n*sizeof(uint64_t));if(!ok)break;for(int r=0;r<n;++r){auto v=t.rows[k][r];if(v&~valid){ok=false;break;}hash=session09::hashWord(session09::hashWord(hash,uint32_t(v)),uint32_t(v>>32));if(k==platformer::Terrain12::Wind&&v)t.windRoom[r/platformer::roomRows]=true;}}
    char tail=0;ok=ok&&hash==header[4]&&read(fd,&tail,1)==0;close(fd);if(!ok)return false;
    w.terrain12=&t;if(!platformer::validSpawn(w,spawn.x/platformer::unit,spawn.y/platformer::unit)){w.terrain12=nullptr;return false;}return true;
}
}
