#include "input_mapping.hpp"
#include <algorithm>
#include <cstdio>

// Baseline implementation from Config::mapButtons, retained only in this regression.
static unsigned baseline(unsigned raw, const unsigned (&buttons)[4],
                         const std::array<uint32_t, 4>& face, bool dualJump,
                         bool circleJump, bool replayChord, bool practice) {
  unsigned result=raw;
  for(auto b:buttons)result&=~b;
  if(dualJump&&circleJump){
   if(raw&(buttons[0]|(practice?0u:buttons[3])))result|=buttons[0];
   if(raw&buttons[1])result|=buttons[1];
   if(raw&buttons[2])result|=buttons[2];
   if(practice&&(raw&buttons[3]))result|=buttons[3];
  }else if(dualJump){
   if(raw&(buttons[0]|buttons[1]))result|=buttons[0];
   if(raw&buttons[2])result|=buttons[2];
   if(raw&buttons[3])result|=buttons[replayChord?3:1];
  }else for(unsigned i=0;i<4;++i)if(face[i]<4&&(raw&buttons[face[i]]))result|=buttons[i];
  return result;
}

int main() {
    constexpr unsigned buttons[] = {0x4000, 0x8000, 0x1000, 0x2000};
    std::array<uint32_t, 4> face{0, 1, 2, 3};
    unsigned cases = 0;
    do {
        for (unsigned mask = 0; mask < 16; ++mask) {
            for (unsigned flags = 0; flags < 16; ++flags) {
                // Non-face input includes direction/shoulder bits.
                unsigned raw = 0x110;
                for (unsigned i = 0; i < 4; ++i) {
                    if (mask & (1u << i)) raw |= buttons[i];
                }
                const bool dual = flags & 1, circle = flags & 2;
                const bool chord = flags & 4, practice = flags & 8;
                const auto expected = baseline(raw, buttons, face, dual, circle, chord, practice);
                const auto actual = input_mapping::mapButtons(raw, buttons, face, dual, circle, chord, practice);
                if (actual != expected) {
                    std::fprintf(stderr, "Mapping regression: mask=%u flags=%u\n", mask, flags);
                    return 1;
                }
                ++cases;
            }
        }
    } while (std::next_permutation(face.begin(), face.end()));
    std::printf("%u input combinations match the baseline\n", cases);
    return 0;
}
