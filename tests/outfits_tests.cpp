#include "outfits.hpp"
#include "cinematic_wear.hpp"
#include "settings.hpp"
#include "game_session.hpp"
#include "test_check.hpp"
int main(){
    for(unsigned m=0;m<8;++m){
        session09::Stats st{};if(m&1)st.inventory=1;if(m&2)st.awards|=dialogue20::shoes;if(m&4)st.awards|=perf232::victoryFlag;
        JK_CHECK(outfit251::observedWearMask(st,0)==(m&3));
        for(unsigned available=0;available<4;++available)
            JK_CHECK(outfit251::observedEndingCompatible(st,0,available)==((m&3&~available)==0));
        JK_CHECK(outfit251::observedWearMask(st,outfit251::toggles)==0);
    }
    {
        static cinematic_wear::Data d{};
        static cinematic257::preview::Data a{};
        d.magic=cinematic_wear::magic;d.version=1;d.actorChecksum=a.checksum=123;
        d.poses=cinematic257::preview::poseCount;d.draws=cinematic257::preview::drawCount;
        d.width=cinematic_wear::width;d.height=cinematic_wear::height;
        a.pose[0]={0,0,48,48};d.pose[0][0]={0,0,4,4,1,2};d.pose[1][0]={4,0,4,4,8,9};
        d.flags[0]=3;d.checksum=cinematic_wear::checksum(d);
        JK_CHECK(cinematic_wear::valid(d)&&cinematic_wear::matches(d,a));
        JK_CHECK(cinematic_wear::layers(1,3)==1&&cinematic_wear::layers(2,1)==0);
        ++a.checksum;JK_CHECK(!cinematic_wear::matches(d,a));--a.checksum;
        d.pose[1][0].dx=47;d.checksum=cinematic_wear::checksum(d);
        JK_CHECK(cinematic_wear::valid(d)&&!cinematic_wear::matches(d,a));
        d.flags[0]=4;d.checksum=cinematic_wear::checksum(d);JK_CHECK(!cinematic_wear::valid(d));
    }
    {session09::Stats s{};JK_CHECK(outfit251::observedEndingCompatible(s,0));
     s.inventory=1;JK_CHECK(!outfit251::observedEndingCompatible(s,0));
     JK_CHECK(outfit251::observedEndingCompatible(s,1u<<outfit251::Cap));
     s.awards=dialogue20::shoes;JK_CHECK(!outfit251::observedEndingCompatible(s,1u<<outfit251::Cap));
     JK_CHECK(outfit251::observedEndingCompatible(s,(1u<<outfit251::Cap)|(1u<<outfit251::Shoes))); }
using namespace outfit251;session09::Stats s{};unsigned d=0;JK_CHECK(!toggle(s,d,Cap));s.inventory=1;s.awards=dialogue20::shoes|dialogue20::goldRing|perf232::victoryFlag;JK_CHECK(owned(s,Crown)&&owned(s,Ring));JK_CHECK(enabled(s,d,Cap)&&toggle(s,d,Cap)&&!enabled(s,d,Cap));JK_CHECK(owned(s,Cap)&&!toggle(s,d,Ring)&&toggle(s,d,Shoes)&&toggle(s,d,Crown));for(unsigned old=0;old<72;++old){auto n=packOptions(old,d);JK_CHECK(validOptions(n)&&oldOptions(n)==old&&disabledOptions(n)==d);}JK_CHECK(!validOptions(72*2));experience13::Menu m;m.go(experience13::Menu::Inventory);JK_CHECK(m.entries()==5);m.move(-1);JK_CHECK(m.selected==4);}
