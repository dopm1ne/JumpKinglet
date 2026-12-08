// Private PSP diagnostic implementation, included once by psp_main.cpp.
// Transitional boundary: these suites still share the main runtime's state.
// Keep report names, compile-time guards and test order stable during extraction.
// Do not include this file from headers or other translation units.

#include "transition_audit_route.hpp"

static void reportIoFailure(const char* path, const char* operation, int error) {
    char detail[96];
    std::snprintf(detail, sizeof(detail), "io_%s_errno_%d_free_kib_%u",
                  operation, error, unsigned(sceKernelTotalFreeMemSize()/1024));
    mark222(path, detail);
}
static diagnostic::ReportIo reportIo(reportIoFailure);


alignas(64) static unsigned int serialList232[16384];
#include "psp_suites/render_performance.inc"
#include "psp_suites/physics_reference.inc"
#include "psp_suites/content_cinematics.inc"
#include "psp_suites/stress_audio_ui.inc"
#include "psp_suites/transition_and_outfit.inc"
#include "psp_suites/legacy_reports.inc"
#include "psp_suites/dispatch.inc"
