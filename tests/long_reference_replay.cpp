#include "reference_replay.hpp"
#include "long_reference_input.hpp"
#include <cstdio>
#include <memory>

namespace {
struct Close { void operator()(FILE* f) const { if(f)std::fclose(f); } };
using File=std::unique_ptr<FILE,Close>;
replay253::State state(const long_reference::State& s){return {s.x,s.y,s.vx,s.vy,s.flags};}
struct Audit {
    replay253::Metrics continuous{},independent{};
    platformer::Player player{};
    unsigned ticks=0,skipped=0,invalidSeeds=0;
    bool blocked=true;
};
bool differs(const replay253::Metrics& m){
    return m.invalid||m.groundDiff||m.knockDiff||m.maxPos>64||m.maxVel>10;
}
void emit(const char* name,const Audit& a){
    if(!a.ticks)return;
    const auto& c=a.continuous;const auto& i=a.independent;
    const char* classification=!c.n?"blocked":differs(c)?"different":a.skipped?"partial_suffix_within_tolerance":"within_tolerance";
    std::printf("%s,%u,%u,%u,%d,%d,%u,%u,%u,%s,%u,%u,%d,%d,%u,%u,%u,%s\n",
        name,a.ticks,c.n,a.skipped,c.maxPos,c.maxVel,c.invalid,c.groundDiff,c.knockDiff,classification,
        a.invalidSeeds,i.n,i.maxPos,i.maxVel,i.invalid,i.groundDiff,i.knockDiff,
        !i.n?"blocked":differs(i)?"different":a.invalidSeeds?"partial_within_tolerance":"within_tolerance");
}
}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    File reference(std::fopen(argv[1],"rb")),input(std::fopen(argv[2],"r"));
    if(!reference||!input)return 3;
    static platformer::Terrain12 terrain;
    replay253::Header h{};
    if(!replay253::header(reference.get(),h,terrain))return 4;
    if(std::fclose(reference.release())!=0)return 4;
    platformer::World world{terrain.rows[0].data(),43,{358,66,2560,2560,12,36,896,0,1,62,128}};
    world.terrain12=&terrain;world.controlProfile11=true;world.parity253=true;
    world.slopeFidelity022=true;world.bodyOnly253=true;
    std::puts("case,ticks,compared,skipped,max_pos_q8,max_vel_q8,invalid,ground_diff,knock_diff,classification,invalid_seed_rows,independent_compared,independent_max_pos_q8,independent_max_vel_q8,independent_invalid,independent_ground_diff,independent_knock_diff,independent_classification");
    long_reference::Row previous{},row{};
    Audit audit{};
    char line[512];unsigned lineNo=0;
    while(std::fgets(line,sizeof line,input.get())){
        ++lineNo;
        const auto length=std::strlen(line);
        if(!length||line[length-1]!='\n'||!long_reference::parse(line,row)||
           (row.index!=0&&(!audit.ticks||!long_reference::continues(previous,row)))){
            std::fprintf(stderr,"Invalid or discontinuous reference row %u\n",lineNo);
            return 5;
        }
        if(row.index==0){
            emit(previous.name,audit);audit={};
        }
        ++audit.ticks;
        auto seed=replay253::seed(state(row.before),true);
        const bool valid=platformer::validBody(world,seed);
        if(!valid)++audit.invalidSeeds;
        // Always compare the independent valid seeds as well as the continuous
        // suffix. Never relocate invalid samples or silently stitch segments.
        world.tick12=static_cast<unsigned>(row.tick);world.windOverride253=row.wind;
        replay253::Tick tick{};tick.after=state(row.after);
        replay253::Case c{};
        if(valid){
            auto independent=seed;
            platformer::step(independent,replay253::input(row.keys),world);
            replay253::compare(audit.independent,independent,tick,true,world,nullptr,c,row.index);
        }
        if(audit.blocked&&valid){audit.player=seed;audit.blocked=false;}
        if(audit.blocked)++audit.skipped;
        else{
            platformer::step(audit.player,replay253::input(row.keys),world);
            replay253::compare(audit.continuous,audit.player,tick,true,world,nullptr,c,row.index);
        }
        previous=row;
    }
    if(std::ferror(input.get())||!lineNo)return 5;
    emit(previous.name,audit);
    if(std::fclose(input.release())!=0||std::fflush(stdout)!=0||std::ferror(stdout))return 6;
    return 0;
}
