#include "developer_center_core.hpp"
#include "test_check.hpp"
int main(){
    using namespace devcenter;
    Unlock u{};
    JK_CHECK(!u.update(true,true,false,10));
    JK_CHECK(!u.update(true,false,false,11));
    JK_CHECK(!u.update(true,true,false,12));
    JK_CHECK(u.update(true,true,false,13));
    JK_CHECK(!u.update(true,true,false,14));
    JK_CHECK(!u.update(false,true,false,15));
    JK_CHECK(!u.update(true,true,false,16));
    JK_CHECK(!u.update(true,true,true,17));
    JK_CHECK(!u.update(true,true,false,18));
    JK_CHECK(!u.update(true,true,false,139));
    JK_CHECK(!u.update(true,true,false,140));
    JK_CHECK(u.update(true,true,false,141));
    JK_CHECK(!u.update(true,true,false,0xfffffff0u));
    JK_CHECK(!u.update(true,true,false,0xfffffff8u));
    JK_CHECK(u.update(true,true,false,5));
    FrameStats f{};f.add(16684,1);f.add(33368,2);f.add(16684,1);
    JK_CHECK(f.frames==3&&f.missed==1&&f.maxUs==33368&&f.elapsed==66736);
    AudioSnapshot a{100,2,3,4,10,10},b{143,2,3,4,10,10};
    auto window=audioWindow(a,b,2000000);
    JK_CHECK(window.status==Status::Sampled&&window.a==43&&window.elapsedUs==2000000);
    b.late++;JK_CHECK(audioWindow(a,b,2000000).status==Status::Fail);
    b.late--;b.empty++;JK_CHECK(audioWindow(a,b,2000000).status==Status::Fail);
    b.empty--;b.request=11;JK_CHECK(audioWindow(a,b,2000000).status==Status::Blocked);
    JK_CHECK(audioWindow(a,a,2000000).status==Status::Blocked);
    AudioSnapshot silent{100,0,0,0,0,0},silentAfter{101,0,0,0,0,0};
    JK_CHECK(audioWindow(silent,silentAfter,2000000).status==Status::Blocked);
    static_assert(batteryPercentValid(100)&&!batteryPercentValid(101)&&!batteryPercentValid(-1));
    static_assert(batteryVoltageValid(3800)&&!batteryVoltageValid(-2145058810)&&!batteryVoltageValid(0));
    static_assert(batteryTempValid(45)&&!batteryTempValid(-1)&&!externalPowerValid(-1));
    Results r{};for(auto x:r)JK_CHECK(x.status==Status::NotRun);
}
