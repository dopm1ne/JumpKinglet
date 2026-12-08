#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace ui202 {
inline constexpr unsigned authorPrefixLength=20,authorNameLength=7;

// Presentation-only obfuscation, not encryption. Decode once into fixed
// storage; volatile reads prevent constant-folding the encoded payload.
inline const char* authorCredit() noexcept {
    static const auto decoded = [] {
        static const volatile std::uint8_t encoded[] = {
            0xf5, 0xc2, 0xce, 0xca, 0xd7, 0xcb, 0xc2, 0xca, 0xc2,
            0xc9, 0xd3, 0xc6, 0xd3, 0xce, 0xc8, 0xc9, 0x87, 0xc5,
            0xde, 0x87, 0xc3, 0xc8, 0xd7, 0xca, 0x96, 0xc9, 0xc2
        };
        std::array<char, sizeof(encoded) + 1> result{};
        for (std::size_t i = 0; i < sizeof(encoded); ++i)
            result[i] = static_cast<char>(encoded[i] ^ 0xa7u);
        return result;
    }();
    return decoded.data();
}

} // namespace ui202
