#include "psp_effects.hpp"
#include "test_check.hpp"

int main(){
    using namespace platformer;
    psp_effects::Dust d{};
    JK_CHECK(d.age==14);
    d.emit(80*unit,2*roomHeight*unit+300*unit,true);
    JK_CHECK(d.room==2&&d.age==0&&d.landing);
    JK_CHECK(d.x==psp_viewport::screenLeft+psp_viewport::screenPixels(80*unit+bodyWidth/2));
    JK_CHECK(d.y==psp_viewport::screenPixels(300*unit+bodyHeight));
    d.age=13;
    d.emit(120*unit,roomHeight*unit+40*unit,false);
    JK_CHECK(d.room==1&&d.age==0&&!d.landing);
    JK_CHECK(d.y==psp_viewport::screenPixels(40*unit+bodyHeight));
}
