#pragma once

#include <array>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace diagnostic {
// Main-thread-only diagnostic I/O. The caller owns every returned FILE*.
// No heap allocations beyond libc's own stream implementation.
class ReportIo {
public:
    using ErrorSink = void (*)(const char*, const char*, int);
    explicit ReportIo(ErrorSink sink) noexcept : sink_(sink) {}
    unsigned errors() const noexcept { return errors_; }

    FILE* open(const char* path, const char* mode) {
        FILE* file = std::fopen(path, mode);
        if (!file) { failure(path, "open", errno); return nullptr; }
        for (auto& entry : files_) {
            if (!entry.file) {
                entry.file = file;
                std::snprintf(entry.path, sizeof(entry.path), "%s", path);
                return file;
            }
        }
        std::fclose(file);
        failure(path, "tracking_capacity", EMFILE);
        return nullptr;
    }

    int print(FILE* file, const char* format, ...) __attribute__((format(printf, 3, 4))) {
        if (!file) { failure("unknown", "print", EINVAL); return -1; }
        va_list args;
        va_start(args, format);
        const int result = std::vfprintf(file, format, args);
        va_end(args);
        if (result < 0) failure(pathFor(file), "write", errno);
        return result;
    }

    int flush(FILE* file) {
        if (!file) { failure("unknown", "flush", EINVAL); return EOF; }
        const int result = std::fflush(file);
        if (result != 0 || std::ferror(file)) {
            failure(pathFor(file), "flush", result != 0 ? errno : EIO);
            return EOF;
        }
        return 0;
    }

    int close(FILE* file) {
        if (!file) { failure("unknown", "close", EINVAL); return EOF; }
        Entry* entry = find(file);
        const bool hadError = std::ferror(file) != 0;
        const int result = std::fclose(file);
        const int error = errno;
        if (result != 0 || hadError)
            failure(entry ? entry->path : "unknown", "close", result != 0 ? error : EIO);
        if (entry) *entry = {};
        return result != 0 || hadError ? EOF : 0;
    }

private:
    struct Entry { FILE* file = nullptr; char path[128]{}; };
    std::array<Entry, 12> files_{};
    ErrorSink sink_ = nullptr;
    unsigned errors_ = 0;
    Entry* find(FILE* file) {
        for (auto& entry : files_) if (entry.file == file) return &entry;
        return nullptr;
    }
    const char* pathFor(FILE* file) {
        const auto* entry = find(file);
        return entry ? entry->path : "unknown";
    }
    void failure(const char* path, const char* operation, int error) {
        const int saved = errno;
        ++errors_;
        // Bound error logging even when the storage device is unavailable.
        if (sink_ && errors_ <= 32) sink_(path, operation, error ? error : EIO);
        errno = saved;
    }
};
} // namespace diagnostic
