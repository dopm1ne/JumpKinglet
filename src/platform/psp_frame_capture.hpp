#pragma once

#include <cstdint>

namespace psp_capture {

// The caller owns the aligned GU command list and must ensure the previous
// render has completed. Main-thread only; never call inside timed windows.
std::uint32_t frameHash(unsigned int* commandList, int left, int width);
bool writeRgb565(unsigned int* commandList, const char* path);
bool writePng(unsigned int* commandList, const char* path);

} // namespace psp_capture
