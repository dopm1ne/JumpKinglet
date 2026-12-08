#include "victory_presentation.hpp"
#include "cinematic_timeline.hpp"
#include "cinematic_credits.hpp"
#include "cinematic_actors.hpp"
#include "cinematic_scene.hpp"
#include "cinematic_actor_preview.hpp"
#include "cinematic_sky_preview.hpp"
#include "control_profile.hpp"
#include "test_check.hpp"
#include "credit_render.hpp"
#include <cstring>

template<class D> static void seal(D& data){
    const auto* p=reinterpret_cast<const uint8_t*>(&data);uint32_t h=2166136261u;
    for(std::size_t i=64;i<sizeof(D);++i)h=(h^p[i])*16777619u;
    data.checksum=h;
}
static void previewFaults(){
    namespace p=cinematic257::preview;
    namespace s=cinematic257::sky;
    static p::Data actor{};
    actor.magic=p::magic;actor.version=1;actor.frames=p::frameCount;actor.draws=p::drawCount;actor.poses=p::poseCount;
    for(auto& pose:actor.pose)pose={0,0,1,1};
    // Distribute the known number of draws deterministically over all frames.
    for(unsigned i=0;i<=p::frameCount;++i)actor.offset[i]=uint16_t(uint32_t(i)*p::drawCount/p::frameCount);
    seal(actor);JK_CHECK(p::valid(actor));
    actor.atlas[0]^=1;JK_CHECK(!p::valid(actor));actor.atlas[0]^=1;
    auto saved=actor.offset[2];actor.offset[2]=actor.offset[1];seal(actor);JK_CHECK(!p::valid(actor));
    actor.offset[2]=saved;actor.draw[0].pose=p::poseCount;seal(actor);JK_CHECK(!p::valid(actor));
    actor.draw[0].pose=0;actor.pose[0].w=65;seal(actor);JK_CHECK(!p::valid(actor));
    actor.pose[0].w=1;seal(actor);JK_CHECK(p::valid(actor));
    static s::Data sky{};sky.magic=s::magic;sky.version=1;seal(sky);JK_CHECK(s::valid(sky));
    sky.midground[0]^=1;JK_CHECK(!s::valid(sky));sky.midground[0]^=1;sky.version=2;JK_CHECK(!s::valid(sky));
}
static void creditGeometry() {
    ui20::Metrics metrics{};
    for (auto& g : metrics) { g.w=4; g.h=7; g.body=6; }
    auto& a=metrics[ui20::glyphIndex(U'A')];
    a.x=10; a.y=20; a.cx=1; a.cy=-2;
    std::array<credit_render::Vertex, 4> vertices{};
    unsigned count=0;
    credit_render::appendLine("A A", 40, 100, 100, metrics, vertices, count);
    JK_CHECK(count==4);
    JK_CHECK(vertices[0].u==10 && vertices[0].v==20 && vertices[0].x==92 && vertices[0].y==38);
    JK_CHECK(vertices[1].u==14 && vertices[1].v==27 && vertices[1].x==96 && vertices[1].y==45);
    JK_CHECK(vertices[2].x==104 && vertices[3].x==108);
    credit_render::appendLine("A", 40, 100, 100, metrics, vertices, count);
    JK_CHECK(count==4); // no overflow after filling the bounded buffer
    count=0;
    credit_render::appendLine(" ", 40, 100, 100, metrics, vertices, count);
    JK_CHECK(count==0);
    credit_render::appendLine("AAAA", 40, 100, 6, metrics, vertices, count);
    JK_CHECK(count==2); // existing ellipsis fit behaviour
}
int main(){creditGeometry();previewFaults();using cinematic257::cellAt;static_assert(cellAt(0).u==0&&cellAt(10).u==0&&cellAt(11).u==64&&cellAt(23).u==128);static_assert(cellAt(212).v==0&&cellAt(213).v==64&&cellAt(224).u==64&&cellAt(332).v==64&&cellAt(333).u==0&&cellAt(333).v==0);static_assert(cinematic257::cameraAt(274).x==-24528&&cinematic257::cameraAt(1386).y==24528);static_assert(cinematic257::cameraAt(1390).x==-27600&&cinematic257::cameraAt(2035).x==-336336&&cinematic257::cameraAt(5340).y==-43824);session09::Stats s{};using polish256::MainAction;JK_CHECK(polish256::mainAction(false,s,false)==MainAction::StartNew);JK_CHECK(polish256::mainAction(true,s,false)==MainAction::Resume);JK_CHECK(polish256::mainAction(true,s,true)==MainAction::Blocked);JK_CHECK(polish256::resumable(true,s));s.awards=perf232::victoryFlag;JK_CHECK(polish256::resumable(true,s));content240::complete(s);JK_CHECK(polish256::mainAction(true,s,false)==MainAction::StartNew);JK_CHECK(!polish256::resumable(true,s));JK_CHECK(!polish256::resumable(false,s));s={};JK_CHECK(polish256::resumable(true,s));controls11::LocationIntro l;l.notifyKnown=true;l.tick(2,false);JK_CHECK(!l.text());l.tick(2,true);JK_CHECK(l.text()&&!l.small&&!std::strcmp(l.text(),"Redcrown Woods"));l.tick(6,true);JK_CHECK(l.text()&&!l.small&&l.titleScreen()==6);l.tick(4,true);JK_CHECK(l.small&&l.titleScreen()==2);l={};l.notifyKnown=true;l.highestUnlock=15;l.tick(17,true);JK_CHECK(l.small&&l.titleScreen()==15);polish256::Flight f;for(int i=0;i<20;++i)f.step();JK_CHECK(f.x>0&&f.y<0&&f.vx==2.5f);JK_CHECK(polish256::flyingFrame(0)==0&&polish256::flyingFrame(2)==1&&polish256::flyingFrame(4)==2&&polish256::flyingFrame(6)==0);}
