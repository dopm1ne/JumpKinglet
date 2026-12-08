#include "parallax.hpp"
#include "packed_tiles93.hpp"
#include <array>
#include "settings.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"failure: %s\n",#x);return 1;}}while(0)
int main(int argc,char** argv){using namespace parallax19;
 {std::array<uint8_t,64*3> out{};std::array<uint8_t,66> packed{};packed[0]=6;for(unsigned i=1;i<65;++i)packed[i]=uint8_t(i);packed[65]=0;
 // Two references require two bytes after the literal.
 std::array<uint8_t,67> validBlock{};std::copy(packed.begin(),packed.end(),validBlock.begin());validBlock[66]=1;
 CHECK(packed93::decode(validBlock.data(),validBlock.size(),out.data(),out.size()));CHECK(std::memcmp(out.data(),out.data()+64,64)==0&&std::memcmp(out.data(),out.data()+128,64)==0);
 CHECK(!packed93::decode(packed.data(),packed.size(),out.data(),out.size()));validBlock[65]=1;CHECK(!packed93::decode(validBlock.data(),validBlock.size(),out.data(),out.size()));
 CHECK(!packed93::decode(validBlock.data(),validBlock.size(),out.data(),63));const uint8_t p[]={1,2,3};CHECK(packed93::checksum(p,3)==0x56cf37abu);}
 Layer l{baseBytes,512,256,480,240,1,1,0,70,10000,0,0};
 Header h{};h.tag=magic;h.screen=14;h.count=1;h.bytes=baseBytes+512*256*2;h.layer[0]=l;
 CHECK(valid(h,14));CHECK(!valid(h,15));CHECK(!eligible(13));CHECK(eligible(42));CHECK(phase(l,60,true)==10);CHECK(phase(l,600,false)==0);l.speedMilli=-10000;CHECK(phase(l,60,true)==470);l.cx=2;l.cy=4;l.w=128;l.h=96;l.fps=8;CHECK(frame(l,60,true)==0);CHECK(frame(l,8,true)==1);CHECK(frame(l,8,false)==0);
 h.layer[0].offset=limit;CHECK(!valid(h,14));h.layer[0].offset=baseBytes;h.layer[0].tw=500;CHECK(!valid(h,14));h.layer[0].tw=512;h.layer[0].fps=61;CHECK(!valid(h,14));
 h.layer[0].fps=0;h.layer[0].w=1;CHECK(!valid(h,14));
 h.layer[0].w=62;h.count=8;for(unsigned i=1;i<h.count;++i)h.layer[i]=h.layer[0];
 CHECK(!valid(h,14));h.count=1;CHECK(valid(h,14));
 if(argc>1){unsigned total=0;for(int i=1;i<=43;++i)if(eligible(i)){char f[512];std::snprintf(f,sizeof(f),"%s/parallax19-%02d.bin",argv[1],i);auto* fp=std::fopen(f,"rb");CHECK(fp);Header v{};CHECK(std::fread(&v,1,sizeof(v),fp)==sizeof(v));CHECK(valid(v,i));CHECK(!std::fseek(fp,0,SEEK_END));CHECK(std::ftell(fp)==long(sizeof(v)+v.bytes));std::fclose(fp);total+=v.count;}CHECK(total==50);}
 // Legacy settings migration: old files are read and preserved.
 using S=game_settings::Store;S::Rec legacy{0x34434b4a,7,80,60,1,0,0,1,2,3,5,0};legacy[11]=S::checksum(legacy);
 CHECK(safe14::writeRecord("jk14-options-a.cfg",legacy));game_settings::Config c;S st;CHECK(st.load(c)&&c.profile==2&&c.progress==ui20::Progress::Off&&c.parallax&&c.sfx==60);c.parallax=false;CHECK(st.save(c));S newer;game_settings::Config restored;CHECK(newer.load(restored)&&!restored.parallax&&restored.profile==2&&restored.progress==ui20::Progress::Off);S::Rec check{};CHECK(safe14::readRecord("jk14-options-a.cfg",check)==safe14::Valid&&check==legacy);std::remove("jk14-options-a.cfg");std::remove("jk201-options-a.cfg");std::remove("jk201-options-b.cfg");return 0;}
