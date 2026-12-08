#pragma once

#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>
#include <pspuser.h>
#include <unistd.h>

namespace psp_sidecar {
// Startup-only exact, cache-coherent read. Caller owns destination storage.
bool readUi(const char* path, void* out, std::size_t bytes);

// On success caller owns block and must free after the final GE sync.
// A failed load leaves no partition allocation or published pointer.
template<class Data>
const Data* loadSidecar20(const char* path, SceUID& block, bool (*valid)(const Data&)) {
    static_assert(std::is_trivially_destructible<Data>::value, "sidecar requires trivial destruction");
    if (block >= 0 || access(path, R_OK) != 0) return nullptr;
    block = sceKernelAllocPartitionMemory(2, "JK fidelity", PSP_SMEM_Low, sizeof(Data), nullptr);
    if (block < 0) return nullptr;
    void* memory = sceKernelGetBlockHeadAddr(block);
    if (memory && reinterpret_cast<std::uintptr_t>(memory) % 64 == 0) {
        auto* data = new (memory) Data;
        if (readUi(path, data, sizeof(Data)) && valid(*data)) return data;
    }
    sceKernelFreePartitionMemory(block);
    block = -1;
    return nullptr;
}

} // namespace psp_sidecar
