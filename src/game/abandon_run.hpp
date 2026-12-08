#pragma once

#include "profile_store.hpp"

#include <cerrno>
#include <cstdio>
#include <sys/stat.h>

namespace giveup250 {

inline bool abandon(const session10::Store& s, int campaign, int profile) {
    if (!s.prefix[0] || profile < 0 || profile > 2)
        return false;

    char src[8][96]{}, dst[8][128]{};
    unsigned count = 2;
    for (int i = 0; i < 2; ++i)
        s.path(src[i], sizeof(src[i]), i);

    if (profile == 0) {
        for (int i = 0; i < 2; ++i)
            std::snprintf(src[count++], 96, "jk09-%d-%08x-%c.sav",
                          campaign, unsigned(s.key), 'a' + i);
        for (const char* n : {"jumpkinglet-checkpoint-a.sav",
                              "jumpkinglet-checkpoint-b.sav",
                              "ledge-checkpoint-a.sav",
                              "ledge-checkpoint-b.sav"})
            std::snprintf(src[count++], 96, "%s", n);
    }

    // Resolve every destination before moving anything. Missing saves are normal.
    bool exists[8]{}, moved[8]{};
    struct stat st{};
    for (unsigned i = 0; i < count; ++i) {
        if (stat(src[i], &st) != 0) {
            if (errno != ENOENT)
                return false;
            continue;
        }
        exists[i] = true;
        bool found = false;
        for (unsigned j = 0; j < 1000; ++j) {
            // src[i] is a 96-byte NUL-terminated path; bound the formatter
            // explicitly so the suffix always fits in the destination.
            const int length = std::snprintf(dst[i], sizeof(dst[i]),
                                             "%.95s.abandoned-%03u", src[i], j);
            if (length < 0 || static_cast<size_t>(length) >= sizeof(dst[i]))
                return false;
            if (stat(dst[i], &st) != 0) {
                if (errno != ENOENT)
                    return false;
                found = true;
                break;
            }
        }
        if (!found)
            return false;
    }

    // Best-effort rollback on rename failure, preserving the previous contract.
    for (unsigned i = 0; i < count; ++i) {
        if (!exists[i])
            continue;
        if (std::rename(src[i], dst[i]) != 0) {
            for (unsigned j = 0; j < i; ++j)
                if (moved[j])
                    std::rename(dst[j], src[j]);
            return false;
        }
        moved[i] = true;
    }
    return true;
}

} // namespace giveup250
