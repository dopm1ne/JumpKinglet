#include "automated_diagnostics.hpp"
#include "transition_audit_route.hpp"
#include "runtime_launch.hpp"
#include <cstring>
static_assert(transition_audit::totalFrames(transition_audit::Scope::Full)==43320);
static_assert(transition_audit::totalFrames(transition_audit::Scope::Quick)==2580);
static_assert(transition_audit::totalFrames(transition_audit::Scope::Streaming)==2040);
static_assert(transition_audit::firstArm(transition_audit::Scope::Streaming)==3);
static_assert(transition_audit::endArm(transition_audit::Scope::Quick)==2);
static_assert(transition_audit::screen(4,126)==43);
#include "test_check.hpp"
#include <cstdio>
using namespace platformer;
int main(){
 const auto markers=[](const char* p){return std::strcmp(p,"data/smooth-audit286.txt")!=0;};
 const auto production=runtime_launch::resolve(false,markers);
 JK_CHECK(!production.diagnostic&&production.hybrid&&production.integrated&&production.buffered&&!production.integratedAudit);
 const auto diagnostic=runtime_launch::resolve(true,markers);
 JK_CHECK(diagnostic.diagnostic&&!diagnostic.hybrid&&!diagnostic.integrated&&diagnostic.integratedAudit&&diagnostic.buffered);
 const auto clean=runtime_launch::resolve(true,[](const char*){return false;});
 JK_CHECK(!clean.diagnostic&&!clean.hybrid&&!clean.buffered&&!clean.endingVram&&!clean.galleryCapture);
 const auto gallery=runtime_launch::resolve(false,[](const char* p){return !std::strcmp(p,"data/gallery-capture.txt");});
 JK_CHECK(gallery.galleryCapture&&!gallery.diagnostic);
 JK_CHECK(!diagnostic.galleryCapture);
 const auto quick=runtime_launch::resolve(true,[](const char* p){return !std::strcmp(p,"data/diagnostic250.txt")||!std::strcmp(p,"data/quick-audit94.txt");});
 JK_CHECK(quick.diagnostic&&quick.integratedAudit&&quick.buffered&&quick.endingVram);
 static Terrain12 t;static uint64_t rows[45]{};World w{rows,1};Player p{};JK_CHECK(!diagnostic221::surface(w,Terrain12::Ice,p));w.terrain12=&t;
 t.rows[Terrain12::Solid][43]=(uint64_t(1)<<60)-1;t.rows[Terrain12::Ice][43]=uint64_t(1)<<24;
 JK_CHECK(diagnostic221::surface(w,Terrain12::Ice,p));JK_CHECK(validSpawn(w,p.x/unit,p.y/unit));JK_CHECK(p.y==344*unit-bodyHeight);JK_CHECK(!diagnostic221::surface(w,Terrain12::FloorFall,p));
 JK_CHECK(diagnostic221::input(0,1,1).jump);JK_CHECK(!diagnostic221::input(1,1,1).jump);JK_CHECK(diagnostic221::input(1,1,1).right);JK_CHECK(!diagnostic221::input(60,0,-1).left);JK_CHECK(!diagnostic221::input(0,0,0).right);
 puts("Surface discovery and deterministic input passed");
}
