#pragma once
#include "simulation.hpp"
#include "diagnostic_report_io.hpp"

namespace diagnostic {
struct ReferenceAuditContext {
    platformer::World actual;
    const platformer::Terrain12& imported;
    platformer::Terrain12& reference;
    bool& referenceReady;
    ReportIo& io;
    bool (*cancel)();
    void (*progress)(unsigned,unsigned);
    void (*lifecycle)(const char*,const char*);
};
// Main-thread only; no PSP APIs or rendering dependencies. Caller owns the
// original and reference terrain and provides the existing lifecycle callbacks.
bool runReferenceAudit(ReferenceAuditContext& context);
}
