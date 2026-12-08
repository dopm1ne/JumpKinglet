#include "reference_replay.hpp"
#include "physics_probes.hpp"

#include <cstdio>
#include <memory>

namespace {
struct FileCloser {
    void operator()(FILE* file) const noexcept { if (file) std::fclose(file); }
};
using File = std::unique_ptr<FILE, FileCloser>;

File openFile(const char* path, const char* mode) {
    return File(std::fopen(path, mode));
}
}

int main(int argc, char** argv) {
    if (argc != 4)
        return 2;
    auto input = openFile(argv[1], "rb");
    auto output = openFile(argv[2], "w");
    auto trace = openFile(argv[3], "w");
    if (!input || !output || !trace)
        return 3;

    static platformer::Terrain12 terrain;
    replay253::Header header{};
    if (!replay253::header(input.get(), header, terrain))
        return 4;

    platformer::World world{terrain.rows[0].data(), 43,
        {358,66,2560,2560,12,36,896,0,1,62,128}};
    world.terrain12 = &terrain;
    auto candidate = world;
    candidate.parity253 = true;
    candidate.slopeFidelity022 = true;
    if (auto support = openFile("host-support254.csv", "w"))
        replay253::support254(support.get(), candidate);

    const bool ok = replay253::suite(input.get(), header, world, candidate,
                                     output.get(), trace.get());
    const bool inputOk=std::fclose(input.release())==0;
    const bool outputOk=std::fclose(output.release())==0;
    const bool traceOk=std::fclose(trace.release())==0;
    probes253::run(stdout);
    return ok&&inputOk&&outputOk&&traceOk&&std::fflush(stdout)==0 ? 0 : 5;
}
