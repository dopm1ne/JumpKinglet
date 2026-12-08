#pragma once

namespace transition_audit {

// Arms 1 and 3 preserve the historical integrated ascent comparisons.
// Arm 2 descends; arm 4 reverses at every boundary. These are constructed
// stress routes, not a natural full-game replay.
constexpr unsigned visits(unsigned arm) {
    return arm == 4 ? 127u : 43u;
}
constexpr unsigned frames(unsigned arm) {
    return arm == 1 ? 840u : arm == 2 ? 120u : 12u;
}
constexpr int screen(unsigned arm, unsigned visit) {
    if (arm == 2) return 43 - static_cast<int>(visit);
    if (arm != 4) return static_cast<int>(visit) + 1;
    if (visit == 0) return 1;
    const int boundary = 1 + static_cast<int>((visit - 1) / 3);
    return boundary + ((visit - 1) % 3 != 1 ? 1 : 0);
}

// Focused routes are explicitly separate from full evidence scope.
enum class Scope { Full, Quick, Streaming };
constexpr unsigned firstArm(Scope scope){return scope==Scope::Streaming?3u:1u;}
constexpr unsigned endArm(Scope scope){return scope==Scope::Quick?2u:5u;}
constexpr unsigned scopedFrames(Scope scope,unsigned arm){return scope==Scope::Quick?60u:frames(arm);}
constexpr unsigned totalFrames(Scope scope){
    unsigned total=0;
    for(unsigned arm=firstArm(scope);arm<endArm(scope);++arm)total+=visits(arm)*scopedFrames(scope,arm);
    return total;
}
} // namespace transition_audit
