#include "vram_pages.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (false)

int main() {
    using namespace render_cache;
    static_assert(fitsVram(2*1024*1024));
    static_assert(!fitsVram(reserved + pages * pageBytes - 1));
    alignas(64) static std::array<std::uint16_t, 2*1024*1024/2> vram;
    alignas(64) static std::array<std::uint16_t, pageBytes/2> bg, mid, front;
    vram.fill(0xbeef); bg.fill(0x1234); mid.fill(0x5678); front.fill(0x9abc);
    std::fill(mid.begin() + topBytes/2, mid.end(), 0x7777);
    VramPages cache;
    unsigned calls = 0;
    std::size_t copied = 0;
    auto upload = [&](void* dest, const void* src, std::size_t n) {
        auto* p = static_cast<std::uint16_t*>(dest);
        CHECK(p >= vram.data() + reserved/2 && p + n/2 <= vram.data() + vram.size());
        CHECK(n % 64 == 0);
        std::memcpy(dest, src, n); ++calls; copied += n;
    };
    cache.init(vram.data(), reserved + pages*pageBytes - 1);
    cache.prepare(7, false, bg.data(), mid.data(), front.data(), 2, 3, upload);
    CHECK(calls == 0 && cache.get(0, bg.data()) == bg.data());
    cache.init(vram.data(), sizeof(vram));
    cache.prepare(7, false, bg.data(), mid.data(), front.data(), 2, 3, upload);
    CHECK(calls == 2 && copied == pageBytes + topBytes);
    CHECK(cache.get(0, bg.data()) == cache.slot(0));
    CHECK(cache.get(1, mid.data(), 2) == cache.slot(1));
    CHECK(cache.get(1, mid.data()) == mid.data());
    CHECK(cache.get(2, front.data(), 3) == front.data());
    CHECK(cache.slot(1)[topBytes/2] == 0xbeef && cache.slot(2)[0] == 0xbeef);
    CHECK(vram[reserved/2 - 1] == 0xbeef);
    cache.prepare(7, false, bg.data(), mid.data(), front.data(), 0, 1, upload);
    CHECK(calls == 4 && copied == 2*pageBytes + bottomBytes);
    CHECK(cache.get(1, mid.data()) == cache.slot(1));
    CHECK(cache.slot(1)[topBytes/2] == 0x7777);
    CHECK(cache.get(2, front.data(), 1) == cache.slot(2));
    CHECK(cache.slot(2)[0] == 0xbeef && cache.slot(2)[topBytes/2] == 0x9abc);
    cache.prepare(7, false, bg.data(), mid.data(), front.data(), 0, 1, upload);
    CHECK(calls == 4);
    bg[0] = 0xaaaa;
    cache.prepare(8, false, bg.data(), mid.data(), nullptr, 3, 0, upload);
    CHECK(calls == 5 && cache.slot(0)[0] == 0xaaaa && cache.get(2, front.data()) == front.data());
    cache.prepare(8, true, bg.data(), nullptr, nullptr, 0, 0, upload);
    CHECK(calls == 6);
    cache.prepare(VramPages::endingKey, false, bg.data(), mid.data(), front.data(), 0, 0, upload);
    CHECK(calls == 9 && cache.key() == VramPages::endingKey);
    cache.invalidate();
    // The timed ending path uploads at most one page per frame. An
    // incomplete page always falls back to the identical RAM texture.
    copied=0;calls=0;
    for(unsigned frame=0;frame<3;++frame){
        const auto before=copied;
        cache.prepare(VramPages::endingKey,frame==0,bg.data(),mid.data(),front.data(),0,0,upload,pageBytes);
        CHECK(copied-before==pageBytes&&calls==frame+1);
        const std::uint16_t* source[]={bg.data(),mid.data(),front.data()};
        for(unsigned i=0;i<3;++i)CHECK(cache.get(i,source[i])==(i<=frame?cache.slot(i):source[i]));
    }
    cache.prepare(VramPages::endingKey,false,bg.data(),mid.data(),front.data(),0,0,upload,pageBytes);
    CHECK(copied==3*pageBytes&&calls==3);
    cache.invalidate();
    cache.prepare(4,false,bg.data(),nullptr,nullptr,0,0,upload,topBytes);
    CHECK(cache.get(0,bg.data())==bg.data());
    cache.prepare(4,false,bg.data(),nullptr,nullptr,0,0,upload,bottomBytes);
    CHECK(cache.get(0,bg.data())==cache.slot(0));
    cache.invalidate();
    CHECK(cache.get(0, bg.data()) == bg.data() && cache.key() == -1);
    CHECK(cache.slot(pages) == nullptr);
    std::puts("VRAM bounds, half residency, reload and owner transitions passed");
}
