#include "reference_replay.hpp"
#include "test_check.hpp"
#include <cstdio>

namespace {
using namespace replay253;
void fixture(FILE* f,const Terrain12& terrain){
    const Header h{{'J','K','5','3'},rows,1,0};
    JK_CHECK(std::fwrite(&h,1,sizeof h,f)==sizeof h);
    for(int k=0;k<count;++k)
        JK_CHECK(std::fwrite(terrain.rows[k].data(),sizeof(uint64_t),rows,f)==static_cast<unsigned>(rows));
    uint8_t wind[43]{};
    for(unsigned i=0;i<43;++i)wind[i]=terrain.windRoom[i]?1:0;
    JK_CHECK(std::fwrite(wind,1,sizeof wind,f)==sizeof wind);
    JK_CHECK(std::fflush(f)==0);
    std::rewind(f);
}
}
int main(){
    using namespace replay253;
    static Terrain12 reference{},imported{};
    imported.rows[Terrain12::Solid][0]=2;
    reference.rows[Terrain12::Solid][0]=1;
    reference.rows[Terrain12::ThinSnow][4]=16;
    reference.windRoom[2]=true;
    FILE* f=std::tmpfile();JK_CHECK(f);
    fixture(f,reference);
    Header h{};
    JK_CHECK(headerMatches(f,h,reference));
    JK_CHECK(reference.rows[Terrain12::ThinSnow][4]==16);
    JK_CHECK(std::ftell(f)==long(sizeof(Header)+count*rows*sizeof(uint64_t)+43));
    std::rewind(f);
    JK_CHECK(!headerMatches(f,h,imported));
    JK_CHECK(imported.rows[Terrain12::Solid][0]==2);
    std::rewind(f);
    JK_CHECK(header(f,h,imported));
    JK_CHECK(imported.rows[Terrain12::Solid][0]==1&&imported.windRoom[2]);
    JK_CHECK(imported.rows[Terrain12::ThinSnow][4]==0);
    std::fclose(f);
    imported.rows[Terrain12::Solid][0]=2;
    FILE* report=std::tmpfile();JK_CHECK(report);
    geometry(report,reference,imported);
    std::rewind(report);
    char line[128];JK_CHECK(std::fgets(line,sizeof line,report));
    JK_CHECK(std::fgets(line,sizeof line,report));
    JK_CHECK(std::strcmp(line,"43,0,1,1,1,1\n")==0);
    std::fclose(report);
}
