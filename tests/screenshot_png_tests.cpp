#include "screenshot_png.hpp"
#include <cstdio>
#include <cstdlib>
int main(int argc,char** argv){
    if(argc!=2)return 1;
    screenshot::Chord c;
    const unsigned mask=7,allowed=31;
    if(c.update(3,mask,allowed)||c.update(15,mask,allowed)||!c.update(7,mask,allowed))return 2;
    if(c.filter(7,mask)||c.update(7,mask,allowed)||c.update(1,mask,allowed)||c.update(7,mask,allowed))return 3;
    if(c.update(0,mask,allowed)||!c.update(7,mask,allowed))return 4;
    const uint16_t pixels[]{31,2016,63488,65535,0,0,0,0};
    FILE* f=std::fopen(argv[1],"wb");if(!f)return 5;
    bool ok=screenshot::png([&](const uint8_t* p,size_t n){return std::fwrite(p,1,n,f)==n;},pixels,4,2,4);
    if(std::fclose(f))ok=false;
    unsigned calls=0;
    const bool bad=screenshot::png([&](const uint8_t*,size_t){return ++calls<4;},pixels,4,2,4);
    if(bad||screenshot::png([](const uint8_t*,size_t){return true;},pixels,481,1,481))return 6;
    return ok?0:7;
}
