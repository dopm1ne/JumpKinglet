#pragma once

#include "ui_layout.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace credit_render {

// Native GU 2D sprite layout, stored in RAM until copied into the current
// display list. The GE never reads the mutable layout cache directly.
struct Vertex {
    std::uint16_t u, v;
    std::int16_t x, y, z;
};
static_assert(sizeof(Vertex) == 10);

template<std::size_t N>
void appendLine(const char* text, int y, int center, int limit,
                const ui20::Metrics& metrics,
                std::array<Vertex, N>& out, unsigned& count) {
    char32_t glyphs[ui20::pageCapacity];
    unsigned len = 0;
    while (*text && len < ui20::pageCapacity)
        glyphs[len++] = ui20::utf8(text);
    len = ui20::fit(metrics, glyphs, len, limit);
    const int x = center - ui20::width(metrics, glyphs, len) / 2;
    int pen = 0;
    for (unsigned i = 0; i < len; ++i) {
        const auto& g = metrics[ui20::glyphIndex(glyphs[i])];
        pen += i ? g.spacing + g.left : std::max(0, int(g.left));
        if (glyphs[i] != U' ' && g.w && g.h) {
            if (count > N || N - count < 2) return;
            const int left = x + pen + g.cx;
            const int top = y + g.cy;
            out[count++] = {static_cast<std::uint16_t>(g.x),
                            static_cast<std::uint16_t>(g.y),
                            static_cast<std::int16_t>(left),
                            static_cast<std::int16_t>(top), 0};
            out[count++] = {static_cast<std::uint16_t>(g.x + g.w),
                            static_cast<std::uint16_t>(g.y + g.h),
                            static_cast<std::int16_t>(left + g.w),
                            static_cast<std::int16_t>(top + g.h), 0};
        }
        pen += g.body + g.right;
    }
}

struct Layout {
    std::array<Vertex, 2 * ui20::pageCapacity> heading;
    std::array<Vertex, 10 * ui20::pageCapacity> body;
    unsigned headings = 0, bodies = 0, card = ~0u;
    const ui20::Data* font = nullptr;
};

} // namespace credit_render
