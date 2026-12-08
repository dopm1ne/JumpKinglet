#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace render_cache {
constexpr std::size_t frameBytes = 512 * 272 * 2;
constexpr std::size_t reserved = 2 * frameBytes;
constexpr std::size_t topBytes = 512 * 256 * 2;
constexpr std::size_t bottomBytes = 512 * 128 * 2;
constexpr std::size_t pageBytes = topBytes + bottomBytes;
constexpr unsigned pages = 3;
constexpr bool fitsVram(std::size_t bytes) { return bytes >= reserved + pages * pageBytes; }

// No allocation. Owner changes only after the previous GE list has finished.
// Each slot tracks precisely which swizzled halves have been uploaded.
class VramPages {
    struct Entry {
        const std::uint16_t* source = nullptr;
        unsigned valid = 0;
    };
    std::array<Entry, pages> entries_{};
    std::uint16_t* base_ = nullptr;
    int key_ = -1;
public:
    static constexpr int endingKey = -2;

    void invalidate() { key_ = -1; entries_ = {}; }
    void init(void* base, std::size_t bytes) {
        base_ = fitsVram(bytes) ? static_cast<std::uint16_t*>(base) : nullptr;
        invalidate();
    }
    bool available() const { return base_ != nullptr; }
    int key() const { return key_; }
    std::uint16_t* slot(unsigned i) const {
        return available() && i < pages ? base_ + (reserved + i * pageBytes) / 2 : nullptr;
    }
    template<class Upload>
    void prepare(int key, bool reload, const std::uint16_t* a,
                 const std::uint16_t* b, const std::uint16_t* c,
                 unsigned skipB, unsigned skipC, Upload&& upload,std::size_t budget=pages*pageBytes) {
        if (!available()) return;
        if (key != key_ || reload) { invalidate(); key_ = key; }
        const std::uint16_t* sources[]{a, b, c};
        const unsigned skips[]{0, skipB, skipC};
        for (unsigned i = 0; i < pages; ++i) {
            auto& entry = entries_[i];
            const auto* source = sources[i];
            if (entry.source != source) entry = {source, 0};
            if (!source) continue;
            unsigned missing = (3u & ~skips[i]) & ~entry.valid;
            if (!missing) continue;
            // Do not publish a partly copied page as complete. If the frame
            // budget cannot hold both halves, prefer the visible top half.
            if(missing==3&&budget<pageBytes)missing=budget>=topBytes?1u:budget>=bottomBytes?2u:0u;
            if(!missing)continue;
            const std::size_t offset = missing == 2 ? topBytes : 0;
            const std::size_t bytes = missing == 3 ? pageBytes : missing == 1 ? topBytes : bottomBytes;
            if(bytes>budget)continue;
            upload(slot(i) + offset / 2, source + offset / 2, bytes);
            entry.valid |= missing;
            budget-=bytes;
        }
    }
    const std::uint16_t* get(unsigned i, const std::uint16_t* source,
                             unsigned skip = 0) const {
        const unsigned required = 3u & ~skip;
        if (!source || !required || !available() || i >= pages) return source;
        const auto& entry = entries_[i];
        return entry.source == source && (entry.valid & required) == required ? slot(i) : source;
    }
};
} // namespace render_cache
