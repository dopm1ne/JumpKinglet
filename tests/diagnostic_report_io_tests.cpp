#include "diagnostic_report_io.hpp"
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (false)
namespace {
unsigned observed = 0;
char lastPath[128]{};
char lastOperation[32]{};
int lastError = 0;
void record(const char* path, const char* op, int error) {
    ++observed;
    std::snprintf(lastPath, sizeof(lastPath), "%s", path);
    std::snprintf(lastOperation, sizeof(lastOperation), "%s", op);
    lastError = error;
}
}
int main() {
    diagnostic::ReportIo io(record);
    char path[] = "/tmp/jk-report-XXXXXX";
    const int fd = mkstemp(path);
    CHECK(fd >= 0);
    CHECK(::close(fd) == 0);
    FILE* f = io.open(path, "w");
    CHECK(f && io.print(f, "%s,%d\n", "ok", 7) == 5);
    CHECK(io.flush(f) == 0 && io.close(f) == 0);
    f = io.open(path, "r");
    char row[16]{};
    CHECK(f && std::fgets(row, sizeof(row), f) && std::strcmp(row, "ok,7\n") == 0);
    CHECK(io.close(f) == 0 && io.errors() == 0);
    CHECK(unlink(path) == 0);
    CHECK(io.open(path, "r") == nullptr);
    CHECK(observed == 1 && lastError == ENOENT && std::strcmp(lastPath, path) == 0 && std::strcmp(lastOperation, "open") == 0);
    f = io.open("/dev/full", "w");
    CHECK(f);
    CHECK(io.print(f, "%s", "data") == 4);
    CHECK(io.flush(f) == EOF && lastError == ENOSPC);
    CHECK(io.close(f) == EOF && io.errors() >= 3);
    for (unsigned i = 0; i < 40; ++i) CHECK(io.open(path, "r") == nullptr);
    CHECK(observed == 32 && io.errors() > observed);
    std::puts("Diagnostic report I/O tests passed");
}
