#include "ui_layout.hpp"
#include "character_animation.hpp"
#include "psp_viewport.hpp"
#include "test_check.hpp"
#include <array>

static assets::Pack pack;

static void roomSeamPresentation() {
    using namespace platformer;
    const int seam = roomHeight * unit * 37 - bodyHeight / 2;
    Player player{};
    player.y = seam - 1;
    const psp_viewport::ScenePose before(player, true);
    JK_CHECK(roomOf(before.player) == 37);
    JK_CHECK(before.room == 36);
    JK_CHECK(before.player.y == player.y + 2 * unit);
    JK_CHECK(before.player.x == player.x + unit);
    ++player.y;
    const psp_viewport::ScenePose after(player, true);
    JK_CHECK(after.room == 37 && after.player.y == before.player.y + 1);

    const auto clip = psp_viewport::scissorFromBounds(59, 12, 421, 230);
    JK_CHECK(clip.x == 59 && clip.y == 12 && clip.width == 362 && clip.height == 218);
}

int main(){
    roomSeamPresentation();
    using namespace ui20;
    const char* emoji="\xf0\x9f\x8e\xae!";
    JK_CHECK(utf8(emoji)==0x1f3ae&&utf8(emoji)==U'!');
    for(const char* malformed:{"\xe0\x80\x80","\xed\xa0\x80","\xf4\x90\x80\x80","\xe2\x82"}){
        const char* p=malformed;JK_CHECK(utf8(p)==U'?');
    }
    char32_t shortLabel[3]{};
    JK_CHECK(decodeLabel("ABCDE",shortLabel,3)==3&&shortLabel[2]==U'…');
    JK_CHECK(decodeLabel(nullptr,shortLabel,3)==0);
    JK_CHECK(decodeLabel("ABC",shortLabel,3)==3&&shortLabel[2]==U'C');
    // Compare the linear fitter with the former exhaustive search for
    // representative valid fonts, including negative bearings.
    for(int shift=-2;shift<=2;++shift){
        auto m=bitmapMetrics;
        m[glyphIndex(U'B')].left=shift;
        m[glyphIndex(U'…')].spacing=shift;
        for(int limit=1;limit<=60;++limit){
            std::array<char32_t,8> a{U'A',U'B',U'C',U'B',U'A',U'C',U'B',U'A'},b=a;
            unsigned old=unsigned(b.size());
            if(width(m,b.data(),old)>limit){
                while(old){b[--old]=U'…';if(width(m,b.data(),old+1)<=limit){++old;break;}}
            }
            const unsigned actual=fit(m,a.data(),a.size(),limit);
            JK_CHECK(actual==old);
            for(unsigned i=0;i<actual;++i)JK_CHECK(a[i]==b[i]);
        }
    }
    platformer::Player p{};
    animation18::AnimationPlayer anim{};
    anim.advance(p,pack,p.x,false,false);anim.advance(p,pack,p.x,false,false);
    JK_CHECK(anim.frame==0&&animation18::selected(pack,p,anim,false,false)==0);
    auto& clip=pack.animations[assets::Idle];clip.count=1;clip.frames[0]={19,2};
    anim.frame=99;anim.advance(p,pack,p.x,false,false);
    JK_CHECK(anim.frame==0&&animation18::selected(pack,p,anim,false,false)==19);
    clip.frames[0].cell=65535;
    JK_CHECK(animation18::selected(pack,p,anim,false,false)==0);
}
