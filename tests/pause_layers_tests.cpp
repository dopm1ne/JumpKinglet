#include "pause_layers.hpp"
#include "test_check.hpp"
int main(){
    using M=experience13::Menu;
    M m;
    JK_CHECK(pause_ui::stack(m).count==0);
    m.go(M::Pause);m.selected=4;
    auto s=pause_ui::stack(m);JK_CHECK(s.count==1&&s.layers[0].selected==4);
    m.back=M::Pause;m.extrasBack=M::Pause;m.confirmBack=M::Pause;
    for(auto page:{M::Options,M::Extras,M::Confirm,M::Graphics,M::Controls,M::Audio,M::InGame,M::Inventory,M::Credits,M::Attribution,M::Summary}){
        m.go(page);m.selected=m.entries()-1;s=pause_ui::stack(m);
        JK_CHECK(s.count>=2&&s.layers[0].page==M::Pause&&s.layers[s.count-1].page==page);
        JK_CHECK(s.layers[s.count-1].selected==m.selected);
        if(page==M::Audio)JK_CHECK(s.count==3&&s.layers[0].selected==1&&s.layers[1].page==M::Options&&s.layers[1].selected==2);
        if(page==M::Inventory)JK_CHECK(s.count==3&&s.layers[0].selected==2&&s.layers[1].page==M::Extras&&s.layers[1].selected==0);
    }
    for(int w=0;w<=300;w+=10)for(int row=0;row<5;++row)for(int n=2;n<=6;++n){
        auto a=pause_ui::childPanel(ui202::pauseActions,row,w,n);
        auto b=pause_ui::childPanel(a,n-1,w,n,18);
        JK_CHECK(ui202::inside(a)&&ui202::inside(b)&&a.x<ui202::pauseActions.x&&b.x<=a.x);
        JK_CHECK(a.y+a.h<ui202::objective.y&&b.y+b.h<ui202::objective.y);
        JK_CHECK(a.h>=n*ui202::rowStep+10&&b.h>=n*ui202::rowStep+28);
        const int selectedY=ui202::rowY(a,n-1);
        if(b.x+b.w>a.x+6&&(selectedY+ui202::rowStep+b.h<=ui202::objective.y-5||selectedY-3-b.h>=8))
            JK_CHECK(b.y>=selectedY+ui202::rowStep||b.y+b.h<=selectedY-3);
    }
    // Every nested page returns to its highlighted parent and then the
    // original pause row. Exercise exactly the helper used by the controller.
    for(auto page:{M::Graphics,M::Controls,M::Audio,M::InGame,M::Inventory,M::Credits,M::Attribution,M::Summary}){
        m.go(page);m.selected=m.entries()-1;const auto path=pause_ui::stack(m);
        JK_CHECK(pause_ui::pop(m)&&m.page==path.layers[1].page&&m.selected==path.layers[1].selected);
        JK_CHECK(pause_ui::pop(m)&&m.page==M::Pause&&m.selected==path.layers[0].selected);
        JK_CHECK(!pause_ui::pop(m));
    }
    m.go(M::Confirm);m.selected=1;JK_CHECK(pause_ui::pop(m)&&m.page==M::Pause&&m.selected==4);
    m.back=M::Main;m.go(M::Audio);JK_CHECK(pause_ui::stack(m).count==0&&!pause_ui::pop(m));
}
