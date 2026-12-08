#pragma once
namespace runtime_launch {
// Resolve marker files once, before loading resources or starting workers.
// Diagnostic flags can never activate a diagnostic loop in a dev-off build.
struct Options {
    bool diagnostic, hybrid, integrated, integratedAudit, buffered, endingVram, galleryCapture;
};
template<class Exists> Options resolve(bool developerBuild,Exists exists){
    const bool diagnostic=developerBuild&&exists("data/diagnostic250.txt");
    const bool hybrid=!diagnostic&&exists("data/renderer-hybrid.txt");
    const bool integrated=hybrid&&exists("data/integrated-runtime287.txt");
    const bool integratedAudit=diagnostic&&(exists("data/integrated-audit287.txt")||
        exists("data/quick-audit94.txt")||exists("data/streaming-audit94.txt"));
    return {diagnostic,hybrid,integrated,integratedAudit,
        integrated||integratedAudit||(diagnostic&&exists("data/smooth-audit286.txt")),
        integrated||integratedAudit,
        !diagnostic && exists("data/gallery-capture.txt")};
}
} // namespace runtime_launch
