#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace parity253 {
// 9/35 px/tick²; carry Q8 fractional remainder without changing stored coordinates.
inline int gravity(uint8_t& rem){unsigned n=2304u+rem;rem=uint8_t(n%35);return int(n/35);}
constexpr int round70(int n){return n>=0?(n+35)/70:-((-n+35)/70);}
// Original normal-campaign wind, intensity 0: clipped sine, 0.1 px/tick acceleration.
// Phase is elapsed simulation time; original phase/latch still require parity checks.
inline float windFloat(float seconds){float a=seconds*0.481248856f;float v=2.0f*std::sin(a)+(std::cos(a)>0?1.0f:-1.0f);return std::clamp(v,-1.0f,1.0f)*0.1f;}
inline int wind(unsigned ticks){return int(std::lround(windFloat(float(ticks)/60.0f)*256.0f));}
}
