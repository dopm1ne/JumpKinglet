#pragma once
#include "simulation.hpp"
namespace diagnostic221 {
// Real terrain sidecar search. Only accept non-overlapping bodies with actual support.
// For slopes allow a small drop above the tile: Q8 slope contacts can be fractional.
inline bool surface(const platformer::World& w,int kind,platformer::Player& out){
 using namespace platformer;
 if(!w.terrain12 || kind<Terrain12::FloorRise || kind>Terrain12::Snow)return false;
 for(int r=w.roomCount*roomRows-1;r>=0;--r){auto bits=w.terrain12->rows[kind][r];
  for(int c=0;c<roomColumns;++c){if(!(bits&(uint64_t(1)<<c)))continue;
   for(int dx=-8;dx<=8;dx+=4){int x=c*tilePixels+dx;if(x<0||x>roomWidth-bodyWidth/unit||x>= (c+1)*tilePixels||x+bodyWidth/unit<=c*tilePixels)continue;
    for(int dy=0;dy<tilePixels;++dy){int y=r*tilePixels-bodyHeight/unit+dy;if(y<0)continue;
     if((kind==Terrain12::Ice||kind==Terrain12::Snow)&&dy!=0)continue;
     if(validSpawn(w,x,y)){out={};out.x=x*unit;out.y=y*unit;return true;}
    }
   }
  }
 }
 return false;
}
inline platformer::Input input(unsigned t,unsigned held,int direction){
 // With zero hold, walk for 45 ticks then release. With no direction, coast.
 bool moving=held?t<=held:t<45;
 return {moving&&direction<0,moving&&direction>0,t<held};
}
}
