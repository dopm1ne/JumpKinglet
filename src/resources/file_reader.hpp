#pragma once

#include "file_io.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unistd.h>

namespace resources {

// Asset reader callback. The caller owns the descriptor and serializes reads
// on it: lseek/read changes its file position. No allocation or buffering here.
inline bool readAt(void* context, std::uint32_t offset,
                   void* destination, std::size_t bytes,file_io::ReadHint priority) {
    if (!context || (!destination && bytes != 0))
        return false;
    const int file = *static_cast<int*>(context);
    if (file < 0 || std::uintmax_t(offset) >
                    std::uintmax_t(std::numeric_limits<off_t>::max()))
        return false;
    const auto position = static_cast<off_t>(offset);
    if (lseek(file, position, SEEK_SET) != position)
        return false;

    return file_io::readExact(file, destination, bytes,file_io::assetChunkBytes,priority);
}

inline bool readExactAt(void* context,std::uint32_t offset,void* destination,std::size_t bytes){
    return readAt(context,offset,destination,bytes,file_io::Priority::Demand);
}
inline bool readPrefetchAt(void* context,std::uint32_t offset,void* destination,std::size_t bytes){
    return readAt(context,offset,destination,bytes,file_io::Priority::Prefetch);
}
struct PromotableReader {int fd=-1;const std::atomic<bool>* urgent=nullptr;};
inline bool readPromotableAt(void* context,std::uint32_t offset,void* destination,std::size_t bytes){
    if(!context)return false;
    auto& reader=*static_cast<PromotableReader*>(context);
    return readAt(&reader.fd,offset,destination,bytes,{file_io::Priority::Prefetch,reader.urgent});
}
} // namespace resources
