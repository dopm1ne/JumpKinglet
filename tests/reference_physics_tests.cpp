#include "simulation.hpp"
#include "reference_physics.hpp"
#include "test_check.hpp"
#include <cmath>
using namespace platformer;
// Independent scalar oracle for the original integer-body / triangular overlap.
static bool oracle(const World& w,const Player& p){
    constexpr int tile=tilePixels*unit;
    const int origin=w.roomCount==43?42*roomHeight*unit:0;
    const int x=p.x/unit*unit,y=(p.y-origin)/unit*unit+origin;
    const int width=18*unit,height=26*unit;
    if(x<0||y<0||x+width>roomWidth*unit||y+height>w.roomCount*roomHeight*unit)return false;
    for(int r=y/tile;r<=(y+height-1)/tile;++r)for(int c=x/tile;c<=(x+width-1)/tile;++c){
        const auto bit=uint64_t(1)<<c;
        if(w.terrain12->rows[Terrain12::Solid][r]&bit)return false;
        const int l=std::max(0,x-c*tile),rr=std::min(tile,x+width-c*tile);
        const int top=std::max(0,y-r*tile),b=std::min(tile,y+height-r*tile);
        const bool hits[]={b>tile-rr,b>l,top<tile-l,top<rr};
        for(int k=0;k<4;++k)if(hits[k]&&(w.terrain12->rows[k+1][r]&bit))return false;
    }
    return true;
}
static void broadphase265(){
    static Terrain12 terrain;World w{terrain.rows[0].data(),43};w.terrain12=&terrain;w.parity253=true;
    uint32_t rng=0x265789abu;auto next=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
    for(unsigned pattern=0;pattern<8;++pattern){
        for(auto& m:terrain.rows)m.fill(0);
        for(int r=0;r<43*roomRows;++r)for(int k=0;k<=4;++k){
            // Sparse and dense overlap patterns, including mixed materials.
            terrain.rows[k][r]=(uint64_t(next())<<32|next())&(uint64_t(next())<<32|next());
            if(pattern<4)terrain.rows[k][r]&=(uint64_t(next())<<32|next())&(uint64_t(next())<<32|next());
            if(pattern==0||pattern==7)terrain.rows[k][r]=0;
        }
        for(unsigned i=0;i<12500;++i){
            Player p{};p.x=int(next()%((roomWidth+40)*unit))-20*unit;
            p.y=int(next()%((43*roomHeight+40)*unit))-20*unit;
            if(i%4==0)p.y=42*roomHeight*unit+int(next()%(80*unit))-40*unit;
            JK_CHECK(validBody(w,p)==oracle(w,p));
        }
    }
}
int main(){broadphase265();uint8_t r=0;int n=0;for(int i=0;i<35;++i)n+=parity253::gravity(r);JK_CHECK(n==2304&&r==0);JK_CHECK(parity253::wind(0)==26);JK_CHECK(parity253::wind(390)<0);JK_CHECK(std::abs(parity253::windFloat(2.f))<=.1f);
 static Terrain12 t;static uint64_t grid[45]{};grid[43]=(1ull<<60)-1;t.rows[Terrain12::Solid][43]=grid[43];World w{grid,1};w.terrain12=&t;JK_CHECK(width253(w)==16*unit);JK_CHECK(validSpawn(w,200,320));w.parity253=true;JK_CHECK(width253(w)==18*unit&&height253(w)==26*unit);JK_CHECK(validSpawn(w,199,318));JK_CHECK(!validSpawn(w,200,320));
}
