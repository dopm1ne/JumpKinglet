#include "performance_profile.hpp"
#include "render_policy.hpp"
#include "transition_audit_route.hpp"
#include "audio_block_queue.hpp"
#include <array>
#include <cstdio>
#include <thread>
#include <atomic>
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)
int main(){
    for(unsigned arm=1;arm<=4;++arm){
        unsigned up=0,down=0;
        int previous=transition_audit::screen(arm,0);
        for(unsigned i=1;i<transition_audit::visits(arm);++i){
            const int current=transition_audit::screen(arm,i);
            CHECK(current>=1&&current<=43);
            CHECK(current==previous+1||current==previous-1);
            up+=current>previous;down+=current<previous;previous=current;
        }
        CHECK(up==(arm==2?0u:arm==4?84u:42u));
        CHECK(down==(arm==2||arm==4?42u:0u));
        CHECK(transition_audit::frames(arm)>0);
    }
    static_assert(render_policy::streamDirection(0,100,360)==1);
    static_assert(render_policy::streamDirection(-1,350,360)==1);
    static_assert(render_policy::streamDirection(1,100,360)==1);
    static_assert(render_policy::streamDirection(1,300,360)==-1);
    static_assert(render_policy::streamDirection(10,100,360)==-1);
    static_assert(render_policy::streamDirection(2,100,360)==1);
    static_assert(render_policy::streamDirection(0,359,360)==1);
    static_assert(render_policy::streamDirection(10,0,0)==1);
    static_assert(render_policy::streamDirection(2147483647,-2147483647,2147483647)==-1);

    AudioBlockQueue<unsigned,4> q;unsigned val=0;
    CHECK(!q.tryPop(val));
    for(unsigned cycle=0;cycle<100;++cycle){
        for(unsigned i=0;i<4;++i)CHECK(q.tryPush(cycle*4+i));
        CHECK(q.available()==4&&!q.tryPush(999));
        for(unsigned i=0;i<4;++i)CHECK(q.tryPop(val)&&val==cycle*4+i);
        CHECK(q.available()==0&&!q.tryPop(val));
    }
    // Exercise acquire/release publication with both sides running, not only
    // sequential FIFO order. Do not return from main before joining the worker.
    AudioBlockQueue<unsigned,4> threaded;
    constexpr unsigned count=100000;
    std::thread producer([&](){for(unsigned i=0;i<count;++i){while(!threaded.tryPush(i))std::this_thread::yield();}});
    bool ordered=true;
    for(unsigned i=0;i<count;++i){while(!threaded.tryPop(val))std::this_thread::yield();ordered=ordered&&val==i;}
    producer.join();CHECK(ordered&&threaded.available()==0);
    unsigned safe=0,fast=0;
    for(int screen=1;screen<=43;++screen){
        const auto expected=screen==4||screen==5||screen==14||screen==42?447u:511u;
        CHECK(render_policy::modeForScreen(screen)==expected);
        safe+=expected==447;fast+=expected==511;
    }
    CHECK(safe==4&&fast==39);
    CHECK(render_policy::modeForScreen(0)==0&&render_policy::modeForScreen(44)==0);
    render_policy::Hybrid policy;
    CHECK(policy.select(4,true,true,false)==447);
    CHECK(policy.select(4,true,false,false)==0);
    CHECK(policy.select(4,false,true,false)==0);
    policy.reject();
    CHECK(policy.select(4,true,true,false)==0);
    CHECK(policy.select(4,true,true,true)==447);
    policy.reject();
    CHECK(policy.select(5,true,true,false)==447);
    CHECK(policy.select(6,true,true,false)==511);
    CHECK(policy.select(43,true,true,false)==511);
    static std::array<uint16_t,512*384> page{};
    CHECK(perf230::emptyHalves(page.data())==3);
    page[0]=0x0fff;CHECK(perf230::emptyHalves(page.data())==3);
    page[512*256-1]=0x1000;CHECK(perf230::emptyHalves(page.data())==2);
    page.back()=0xf000;CHECK(perf230::emptyHalves(page.data())==0);
    page[512*256-1]=0;CHECK(perf230::emptyHalves(page.data())==1);
    perf230::Samples s;CHECK(s.q(0,95)==0);
    for(unsigned i=1;i<=120;++i)s.add(i,i*2,3,4,i*3);
    CHECK(s.q(0,95)==114&&s.q(0,99)==119&&s.q(1,95)==228&&s.q(4,99)==357);
    s.add(999,999,999,999,999);CHECK(s.count==120);
    platformer::Player a{},b{};uint32_t h=2166136261u,g=h;
    for(unsigned t=0;t<132;++t){auto in=perf212::input(t);platformer::step(a,in);platformer::step(b,in);h=perf230::mixPlayer(h,a);g=perf230::mixPlayer(g,b);}
    CHECK(h==g);++b.x;CHECK(perf230::mixPlayer(h,a)!=perf230::mixPlayer(h,b));
    std::puts("perf230: empty halves, bounded percentiles, deterministic replay, mutation detection passed");return 0;
}
