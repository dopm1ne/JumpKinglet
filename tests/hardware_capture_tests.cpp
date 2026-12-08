#include "hardware_capture.hpp"
#include "test_check.hpp"
#include <cstdio>
int main(){Hardware16 h;h.begin(4,0,false);h.sample(1000,1,500,20,16000,1024,42,0,false,0);h.sample(17683,2,600,25,16000,2048,41,3600,true,0);h.sample(51049,4,650,25,16000,2048,41,0,false,1);JK_CHECK(h.frames==2&&h.missed==1&&h.transitions==1&&h.dropped==1&&h.loadCount==1&&h.frame.max==33366&&h.frame.bins[16]==1);h.gap();h.sample(1000000,60,500,20,16000,1024,41,0,false,0);JK_CHECK(h.frames==2);h.power(90,25,4000,0,15000,14000,222);h.power(89,27,3950,0,14000,13000,166);JK_CHECK(h.clockMin==166&&h.tempMax==27&&h.freeMin==14000);h.stop();JK_CHECK(h.exportFile("jk-hw-test.csv"));std::remove("jk-hw-test.csv");JK_CHECK(!h.pending&&h.status==1);}
