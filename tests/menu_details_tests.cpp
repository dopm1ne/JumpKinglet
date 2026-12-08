#include "menu_details.hpp"
#include "psp_menu_details.hpp"
#include "menu_navigation.hpp"
#include "test_check.hpp"
namespace {
unsigned panels,arrows,texts,glyphLines,authorLines;
ui202::Panel last{};
void panel(ui202::Panel p){JK_CHECK(ui202::inside(p));last=p;++panels;}
void arrow(int x,int y,bool){JK_CHECK(x>=last.x&&x<last.x+last.w&&y>=last.y&&y<last.y+last.h);++arrows;}
void text(const char* value,int y,int x,int limit,psp_text::Font201,psp_text::Align201,unsigned,unsigned){
    JK_CHECK(value&&y>=last.y&&y<last.y+last.h&&x>=last.x&&x<=last.x+last.w&&limit>0);
    ++texts;if(value==ui202::authorCredit())++authorLines;
}
void glyphs(const char32_t*,unsigned total,unsigned visible,int y,int x,psp_text::Font201,psp_text::Align201,unsigned,unsigned,bool){
    JK_CHECK(visible<=total&&y>=last.y&&y<last.y+last.h&&x>=last.x&&x<=last.x+last.w);++glyphLines;
}
}
int main(){
    const psp_menu_details::Ops ops{panel,arrow,text,glyphs};
    const char* labels[]={"First","Second","Third"};
    psp_menu_details::rows({16,16,160,100},labels,3,1,true,psp_text::Font201::Menu,0,false,nullptr,ops);
    JK_CHECK(panels==1&&arrows==1&&texts==3&&last.h==64);
    JK_CHECK(ui202::inside(psp_menu_details::child(ui202::pauseActions,2,labels,3,0,nullptr)));
    session09::Stats stats{};
    using Page=experience13::Menu;
    for(bool spanish:{false,true})for(bool paused:{false,true}){
        const auto root=ui202::pauseActions;
        const auto parent=pause_ui::childPanel(root,2,100,5);
        for(int i=0;i<3;++i)
            psp_menu_details::draw({Page::Credits,0,i,spanish,paused,0,stats,"Main Babe",nullptr,root,parent},ops);
        psp_menu_details::draw({Page::Attribution,0,0,spanish,paused,0,stats,"Main Babe",nullptr,root,parent},ops);
    }
    JK_CHECK(authorLines==8&&glyphLines>0);

    using M=experience13::Menu;using namespace menu_details;
    for(int width=0;width<=350;width+=5){
        const auto root=rootPanel(width);
        JK_CHECK(ui202::inside(root)&&root.x+root.w==468&&root.x>=266);
        for(int w=0;w<=300;w+=10){
            const auto parent=pause_ui::childPanel(root,2,w,5);
            for(auto page:{M::Summary,M::Inventory,M::Attribution,M::Credits})
                for(int i=0;i<3;++i){
                    const auto p=panel(true,root,parent,page,i),front=panel(false,root,parent,page,i);
                    JK_CHECK(ui202::inside(p)&&ui202::inside(front));
                    JK_CHECK(p.x+p.w<root.x&&p.y+p.h<ui202::objective.y);
                    JK_CHECK(footerY(p)+14<p.y+p.h&&footerY(front)+14<front.y+front.h);
                    if(page==M::Credits&&i<2)JK_CHECK(creditY(p,3)+34<footerY(p));
                }
        }
    }
    // A short page must not cover statistics merely because a separate
    // parent panel extends farther down on the right.
    const auto root=rootPanel(90);
    const ui202::Panel parent{232,60,140,100};
    const auto shortPage=panel(true,root,parent,M::Attribution,0);
    JK_CHECK(!overlaps(shortPage,ui202::pauseStats)&&!overlaps(shortPage,parent));
    JK_CHECK(shortPage.y>=ui202::pauseStats.y+ui202::pauseStats.h);
    const auto ending=panel(true,root,parent,M::Credits,2);
    JK_CHECK(!overlaps(ending,ui202::pauseStats)&&!overlaps(ending,parent));
    using menu_navigation::BackAction;
    for(bool paused:{false,true}){
        M m;m.back=m.extrasBack=m.confirmBack=paused?M::Pause:M::Main;
        m.go(M::Audio);JK_CHECK(menu_navigation::back(m)==BackAction::None&&m.page==M::Options&&m.selected==2);
        JK_CHECK(menu_navigation::back(m)==BackAction::None&&m.page==m.back&&m.selected==(paused?1:3));
        m.go(M::Credits);JK_CHECK(menu_navigation::back(m)==BackAction::None&&m.page==M::Extras&&m.selected==1);
        JK_CHECK(menu_navigation::back(m)==BackAction::None&&m.page==m.extrasBack&&m.selected==2);
        m.go(M::Confirm);m.quitConfirm278=true;JK_CHECK(menu_navigation::back(m)==BackAction::None&&m.page==m.confirmBack&&m.selected==4&&!m.quitConfirm278);
        JK_CHECK(menu_navigation::back(m)==(paused?BackAction::Resume:BackAction::Title));
    }
    JK_CHECK(height(M::Attribution,0)==98&&height(M::Credits,2)==84);
    JK_CHECK(statsY(ui202::pauseStats,3)+14<ui202::pauseStats.y+ui202::pauseStats.h);
}
