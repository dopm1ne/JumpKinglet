#include "menu_layout.hpp"
#include "menu_labels.hpp"
#include "option_rows.hpp"
#include "hud_gutters.hpp"
#include "psp_text_renderer.hpp"
static_assert(psp_text::authorPrefixFace==psp_text::Font201::Menu&&psp_text::authorNameFace==psp_text::Font201::Dialogue);
#include "hud.hpp"
#include <cstring>
#include "game_session.hpp"
#include "ui_layout.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"failure %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(int argc,char** argv){
 using namespace ui202;using M=experience13::Menu;
 M m;CHECK(m.page==M::Title&&!m.pauseBackdrop());
 CHECK(!headerCreditsVisible(m.page==M::Title));
 m.go(M::Main);CHECK(headerCreditsVisible(m.page==M::Title));
 m.go(M::Title);CHECK(!headerCreditsVisible(m.page==M::Title));
 // Independent fingerprint checks exact bytes without a clear-text fixture.
 const char* credit=authorCredit();
 CHECK(std::strlen(credit)==27&&credit==authorCredit());
 std::uint32_t creditHash=2166136261u;
 for(const unsigned char* b=reinterpret_cast<const unsigned char*>(credit);*b;++b)
  creditHash=(creditHash^*b)*16777619u;
 CHECK(creditHash==0x76c89dffu);
 CHECK(authorPrefixLength+authorNameLength==std::strlen(credit));
 for(unsigned i=authorPrefixLength;i<authorPrefixLength+authorNameLength;++i)CHECK((credit[i]>='a'&&credit[i]<='z')||(credit[i]>='0'&&credit[i]<='9'));
 CHECK(std::strcmp(originalCredit,"(C) 2020 Nexile")==0&&headerCreditRgb==0xaaaaaa);
 CHECK(nativeFooterCenter==240&&nativeFooterCenter-nativeFooterWidth/2==480-(nativeFooterCenter+nativeFooterWidth/2));
 // Characterization: both menu renderers retain the exact original row order
 // and the compact front renderer's distinct back affordance.
 for(bool spanish:{false,true}){
  const auto front=menu_ui::labels(spanish,true);
  const auto pause=menu_ui::labels(spanish,false);
  const char* mainExpectedEn[]={"Continue","New Game","Extras","Options","Quit"};
  const char* mainExpectedEs[]={"Continuar","Nueva partida","Extras","Opciones","Salir"};
  const char* optExpectedEn[]={"Graphics","Controls","Audio","In-Game"};
  const char* optExpectedEs[]={"Gráficos","Controles","Audio","En juego"};
  const char* extraExpectedEn[]={"Inventory","Credits","Attribution","Run Stats"};
  const char* extraExpectedEs[]={"Inventario","Créditos","Atribución","Estadísticas"};
  for(int i=0;i<5;++i){
   CHECK(std::strcmp(front.main[i],(spanish?mainExpectedEs:mainExpectedEn)[i])==0);
   CHECK(std::strcmp(front.main[i],pause.main[i])==0);
  }
  for(int i=0;i<4;++i){
   CHECK(std::strcmp(front.options[i],(spanish?optExpectedEs:optExpectedEn)[i])==0);
   CHECK(std::strcmp(front.extras[i],(spanish?extraExpectedEs:extraExpectedEn)[i])==0);
   CHECK(std::strcmp(front.options[i],pause.options[i])==0);
   CHECK(std::strcmp(front.extras[i],pause.extras[i])==0);
  }
  CHECK(std::strcmp(front.options[4],"<")==0&&std::strcmp(front.extras[4],"<")==0);
  CHECK(std::strcmp(pause.options[4],spanish?"Volver":"Back")==0);
  CHECK(std::strcmp(pause.extras[4],pause.options[4])==0);
 }
 for(bool spanish:{false,true}){
  game_settings::Config cfg;cfg.spanish=spanish;cfg.music=70;cfg.sfx=20;
  for(auto page:{M::Graphics,M::Audio,M::InGame,M::Controls}){
   for(bool experimental:{false,true}){
    M menu;menu.experimentalClock=experimental;menu.go(page);
    menu_ui::OptionRows front,pause;
    front.build(menu,cfg,true);pause.build(menu,cfg,false);
    CHECK(front.count==menu.entries()&&pause.count==front.count);
    CHECK(front.parent==pause.parent);
    for(int i=0;i<front.count-1;++i)CHECK(front.rows[i]&&pause.rows[i]&&std::strcmp(front.rows[i],pause.rows[i])==0);
    CHECK(std::strcmp(front.rows[front.count-1],"<")==0);
    CHECK(std::strcmp(pause.rows[pause.count-1],spanish?"Volver":"Back")==0);
    if(page==M::Audio)CHECK(std::strcmp(front.rows[0],spanish?"Música: 70%":"Music: 70%")==0);
    if(page==M::Controls){
     CHECK(std::strcmp(front.rows[0],spanish?"Salto: Cruz":"Jump: Cross")==0);
     cfg.dualJump=true;
     front.build(menu,cfg,true);pause.build(menu,cfg,false);
     CHECK(std::strcmp(front.rows[0],spanish?"Salto: X + Cuadrado":"Jump: X + Square")==0);
     CHECK(std::strcmp(front.rows[1],spanish?"Interactuar: Círculo":"Interact: Circle")==0);
     CHECK(std::strcmp(front.rows[0],pause.rows[0])==0);
     cfg.circleJump=true;
     front.build(menu,cfg,true);pause.build(menu,cfg,false);
     CHECK(std::strcmp(front.rows[0],spanish?"Salto: X + Círculo":"Jump: X + Circle")==0);
     CHECK(std::strcmp(front.rows[1],spanish?"Interactuar: Cuadrado":"Interact: Square")==0);
     CHECK(std::strcmp(front.rows[0],pause.rows[0])==0);
     cfg.dualJump=false;cfg.circleJump=false;
    }
   }
  }
 }
 for(auto p:{mainPanel,childPanel,pauseStats,pauseActions,objective,largePanel})CHECK(inside(p));
 CHECK(mainPanel.x+mainPanel.w<=childPanel.x);CHECK(inside(mainCredit)&&mainCredit.y==17&&mainCredit.y+mainCredit.h<mainPanel.y&&mainPanel.y+mainPanel.h<originalFooterY);CHECK(mainCredit.x+mainCredit.w<=originalCreditRight-originalCreditWidth&&creditPages==3);
 for(bool paused:{false,true}){auto r=rootPanel(paused),d=detailPanel(paused);CHECK(inside(r)&&inside(d));CHECK(r.x+r.w<=d.x||d.x+d.w<=r.x);for(int count=2;count<=6;++count){auto q=fixedRows(d,count);CHECK(q.x==d.x&&q.y==d.y&&q.w==d.w);CHECK(inside(q));CHECK(rowY(q,count-1)+15<=q.y+q.h);}auto q=fixedRows(r,5);CHECK(q.x==r.x&&q.y==r.y&&q.w==r.w);}

 CHECK(pauseStats.x+pauseStats.w<=pauseActions.x);
 {namespace g=ui202::pc278;const auto a=g::project(g::root),b=g::project(g::stats);
  CHECK(a.x==71&&a.y==133&&a.w==91&&a.h==111);
  CHECK(b.x==224&&b.y==133&&b.x+b.w==408&&b.y+b.h==244);
  CHECK(g::x(0)==59&&g::x(480)==421&&g::scale(g::footerY)==251);
  CHECK(g::boxHeight(5)==146&&g::childX<g::root.x+g::root.w&&g::creditY==36);}

 CHECK(rowY(mainPanel,4)+15<mainPanel.y+mainPanel.h);
 CHECK(rowY(pauseActions,4)+15<pauseActions.y+pauseActions.h);CHECK(fixedRows(pauseActions,5).h==100&&rowY(pauseActions,0)-pauseActions.y==7&&fixedRows(pauseActions,5).y+fixedRows(pauseActions,5).h-(rowY(pauseActions,4)+13)==8);
 CHECK(pauseActions.y+pauseActions.h<objective.y);
 for(unsigned t=0;t<240;++t)CHECK(textOffset(t)==5);
 CHECK(textOffset(0)==5&&textOffset(24)==5&&textOffset(48)==5);
 CHECK(inside(compact(childPanel,75,3,false)));CHECK(compact(childPanel,75,3,false).h==58);CHECK(compact(pauseActions,75,6,true).x+compact(pauseActions,75,6,true).w==468);CHECK(pauseContentAt==9&&pauseStatsAt==pauseContentAt&&pauseObjectiveAt==pauseContentAt);
 CHECK(shoulderMotion(false,false,true,false,false).left);
 CHECK(shoulderMotion(false,false,false,true,false).right);
 CHECK(!shoulderMotion(false,false,true,true,false).left&&!shoulderMotion(false,false,true,true,false).right);
 CHECK(!shoulderMotion(false,false,true,false,true).left);
 CHECK(shoulderMotion(true,false,true,true,true).left);
 CaptureChord capture;for(int i=0;i<29;++i)CHECK(!capture.tick(true,1));CHECK(capture.tick(true,1));CHECK(!capture.tick(true,4));CHECK(!capture.tick(false,1));CHECK(!capture.tick(true,1));
 CHECK(titlePromptAlpha(0)==255&&titlePromptAlpha(48)==255&&titlePromptAlpha(60)==127&&titlePromptAlpha(72)==0&&titlePromptAlpha(96)==0&&titlePromptAlpha(108)==127&&titlePromptAlpha(120)==255);
 CHECK(introTicks==540&&introAlpha(0)==0&&introAlpha(60)==0&&introAlpha(120)==255&&introAlpha(300)==255&&introAlpha(360)==0);CHECK(introBlack(359)==255&&introBlack(360)==255&&introBlack(390)==127&&introBlack(420)==0&&introBlack(540)==0);CHECK(skipIntro(100)==360&&skipIntro(430)==430);
 CHECK(titleLine(100,362)==24&&titleLine(350,362)==0);
 m.go(M::Main);CHECK(m.entries()==5);m.move(-1);CHECK(m.selected==4);m.go(M::Pause);CHECK(m.entries()==5);m.move(-1);CHECK(m.selected==4);
 m.back=M::Pause;m.go(M::Options);CHECK(m.pauseBackdrop()&&m.entries()==5);
 m.go(M::Graphics);CHECK(m.entries()==2&&m.optionIndex()==6);m.move(1);CHECK(m.optionIndex()==-1);m.move(1);CHECK(m.selected==0&&m.optionIndex()==6);
 m.experimentalClock=true;m.go(M::Graphics);CHECK(m.entries()==3&&m.optionIndex()==6);m.move(1);CHECK(m.optionIndex()==3);m.move(1);CHECK(m.optionIndex()==-1);
 m.experimentalClock=false;
 m.go(M::Audio);CHECK(m.optionIndex()==0);m.move(1);CHECK(m.optionIndex()==1);
 m.go(M::InGame);CHECK(m.optionIndex()==2);m.move(1);CHECK(m.optionIndex()==5);m.move(1);CHECK(m.optionIndex()==7);
 m.go(M::Controls);CHECK(m.pauseBackdrop()&&m.entries()==5&&m.optionIndex()==-1);
 m.extrasBack=M::Main;m.go(M::Credits);CHECK(!m.pauseBackdrop());m.extrasBack=M::Pause;CHECK(m.pauseBackdrop());
 m.confirmBack=M::Pause;m.go(M::Confirm);CHECK(m.pauseBackdrop()&&m.entries()==2);
 m.slotBack=M::Pause;m.go(M::Slots);CHECK(m.page==M::Main&&!m.pauseBackdrop());
 if(argc==2){
  static ui20::Data fonts{};auto* f=std::fopen(argv[1],"rb");CHECK(f);CHECK(std::fread(&fonts,1,sizeof(fonts),f)==sizeof(fonts));CHECK(std::fclose(f)==0);CHECK(ui20::valid(fonts));
  const auto checkText=[&](const char* p,unsigned font,int limit){char32_t chars[ui20::pageCapacity];unsigned n=0;while(*p&&n<ui20::pageCapacity)chars[n++]=ui20::utf8(p);return ui20::width(fonts.metrics[font],chars,n)<=limit;};
  for(const char* p:{"Continue","New Game","Load Game","Practice","Options","Extras","Quit","Continuar","Nueva partida","Cargar partida","Práctica","Opciones","Salir"})CHECK(checkText(p,0,mainPanel.w-32));
  for(const char* p:{"Resume","Options","Load Game","Extras","Save & Exit","Give Up","Continuar","Opciones","Cargar partida","Guardar y salir","Abandonar","Export Replay","Exportar repetición"})CHECK(checkText(p,0,pauseActions.w-32));
  CHECK(checkText("Objective: Get to the babe at the top!",0,412));CHECK(checkText("Objetivo: ¡Llega a la chica de la cima!",0,412));
  CHECK(checkText(authorCredit(),0,mainCredit.w));CHECK(checkText(originalCredit,0,originalCreditWidth));CHECK(checkText("All progress is saved automatically.",0,nativeFooterWidth));CHECK(checkText("El progreso se guarda automáticamente.",0,nativeFooterWidth));CHECK(checkText("All progress is saved automatically.",0,440));CHECK(checkText("El progreso se guarda automáticamente.",0,440));
  for(const char* p:{"Parallax desactivado","Frecuencia normal","Estadísticas: Triángulo","Restaurar valores","Progreso: pantalla","L / R: izquierda / derecha"})CHECK(checkText(p,0,260));
  CHECK(checkText("REDCROWN WOODS",2,362));
  // Validate the full single-line clock against the optional native menu face.
  static_assert(pc278::x(hud252::timerX) == 68 && pc278::scale(hud252::timerY) == 6);
  for (unsigned ticks : {0u, 51309u, 21600000u, 0xffffffffu}) {
   for (bool precise : {false, true}) {
    char clock[24];
    hud252::timerText(clock, ticks, precise);
    char32_t glyphs[24]{};
    const auto count = ui20::decodeLabel(clock, glyphs, 24);
    const auto ink = ui20::ink(fonts.metrics[0], glyphs, count);
    CHECK(ink.visible && hud252::timerX + ink.left - 1 >= 0);
    CHECK(hud252::timerX + ink.right + 1 <= 480);
    CHECK(hud252::timerY + ink.top - 1 >= 0 && hud252::timerY + ink.bottom + 1 <= 32);
   }
  }
 }
 std::puts("Menu routes, panel bounds, selector, intro and title geometry passed");
}
