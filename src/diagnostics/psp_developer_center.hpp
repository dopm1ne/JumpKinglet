#pragma once
#include "developer_center_core.hpp"
#include "simulation.hpp"

namespace devcenter {
struct Context {
    const platformer::World& world;
    unsigned campaign,resourceMask;
    void* audioOwner;
    AudioSnapshot (*readAudio)(void*);
    void* guList;
    bool (*interrupted)();
};
// No campaign mutations or save access. Only the explicit storage/export
// commands create files inside reports/. Borrow the already initialized GU.
void open(const Context& context);
bool smokeReport(const Context& context,const char* path);
}
