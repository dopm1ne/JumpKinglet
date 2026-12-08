#pragma once
#include <pspuser.h>
#include <atomic>
#include <cstring>

// Single in-flight task. All producer methods are called by the game thread.
class SingleJobWorker {
    SceUID thread_ = -1, wake_ = -1, done_ = -1;
    std::atomic<int> published_{0}, ready_{0}, quit_{0};
    void (*fn_)(void*) = nullptr;
    void* arg_ = nullptr;
    bool busy_ = false;

    static int entry(SceSize n, void* p) {
        SingleJobWorker* self = nullptr;
        if (n != sizeof(self) || !p)
            return -1;
        std::memcpy(&self, p, sizeof(self));
        return self->run();
    }

    int run() {
        while (sceKernelWaitSema(wake_, 1, nullptr) >= 0) {
            if (quit_.load(std::memory_order_acquire))
                break;
            if (!published_.exchange(0, std::memory_order_acq_rel))
                continue;
            fn_(arg_);
            ready_.store(1, std::memory_order_release);
            sceKernelSignalSema(done_, 1);
        }
        return 0;
    }

public:
    SingleJobWorker() = default;
    SingleJobWorker(const SingleJobWorker&) = delete;
    SingleJobWorker& operator=(const SingleJobWorker&) = delete;

    ~SingleJobWorker() {
        close();
    }

    bool init(const char* name, int priority) {
        close();
        quit_.store(0, std::memory_order_release);
        published_.store(0, std::memory_order_relaxed);
        ready_.store(0, std::memory_order_release);
        fn_ = nullptr;
        arg_ = nullptr;
        wake_ = sceKernelCreateSema("jk wake", 0, 0, 1, nullptr);
        done_ = sceKernelCreateSema("jk done", 0, 0, 1, nullptr);
        if (wake_ < 0 || done_ < 0) {
            close();
            return false;
        }
        thread_ = sceKernelCreateThread(name, entry, priority, 32 * 1024, PSP_THREAD_ATTR_USER, nullptr);
        if (thread_ < 0) {
            close();
            return false;
        }
        auto* self = this;
        if (sceKernelStartThread(thread_, sizeof(self), &self) < 0) {
            sceKernelDeleteThread(thread_);
            thread_ = -1;
            close();
            return false;
        }
        return true;
    }

    bool submit(void (*fn)(void*), void* arg) {
        if (thread_ < 0 || busy_ || !fn)
            return false;
        fn_ = fn;
        arg_ = arg;
        busy_ = true;
        ready_.store(0, std::memory_order_release);
        published_.store(1, std::memory_order_release);
        if (sceKernelSignalSema(wake_, 1) < 0) {
            published_.store(0, std::memory_order_release);
            busy_ = false;
            return false;
        }
        return true;
    }

    bool busy() const {
        return busy_;
    }

    bool poll() {
        if (!busy_ || !ready_.load(std::memory_order_acquire))
            return false;
        wait();
        return true;
    }

    void wait() {
        if (busy_) {
            sceKernelWaitSema(done_, 1, nullptr);
            ready_.load(std::memory_order_acquire);
            busy_ = false;
        }
    }

    void close() {
        wait();
        if (thread_ >= 0) {
            quit_.store(1, std::memory_order_release);
            sceKernelSignalSema(wake_, 1);
            sceKernelWaitThreadEnd(thread_, nullptr);
            sceKernelDeleteThread(thread_);
            thread_ = -1;
        }
        if (wake_ >= 0)
            sceKernelDeleteSema(wake_);
        if (done_ >= 0)
            sceKernelDeleteSema(done_);
        wake_ = done_ = -1;
    }
};
