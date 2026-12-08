#include "psp_sidecar_io.hpp"
#include "file_reader.hpp"
#include <fcntl.h>
#include <unistd.h>

namespace psp_sidecar {
bool readUi(const char* path, void* out, std::size_t bytes) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return false;
    bool ok = lseek(fd, 0, SEEK_END) == static_cast<off_t>(bytes) && resources::readExactAt(&fd, 0, out, bytes);
    if (close(fd) != 0) ok = false;
    if (ok) sceKernelDcacheWritebackRange(out, bytes);
    return ok;
}
} // namespace psp_sidecar
