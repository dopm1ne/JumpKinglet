#include <pspuser.h>
#include "gu_renderer.hpp"
#include <pspctrl.h>
#include <psppower.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>

PSP_MODULE_INFO("JKBench", 0, 0, 2);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

alignas(16) static unsigned int list[16384];

constexpr unsigned int warmupFrames = 60;
constexpr unsigned int sampleFrames = 600;
constexpr unsigned int extraSprites = 128;
using Times = std::array<unsigned int, sampleFrames>;

struct Capture {
    Times submit, geWait, presentWait, interval;
    SceInt64 previousPresent;
    unsigned int previousVblank;
    unsigned int warmup;
    unsigned int count;
    unsigned int maxListBytes;
    unsigned long long missedVblanks;
    bool active;
    bool loaded;
};

static Capture capture;
static bool exitRequested;
static bool powerTransition;

static int exitCallback(int, int, void*) {
    exitRequested = true;
    return 0;
}

static int powerCallback(int, int state, void*) {
    constexpr auto transitions = PSP_POWER_CB_SUSPENDING | PSP_POWER_CB_STANDBY
                               | PSP_POWER_CB_RESUMING | PSP_POWER_CB_RESUME_COMPLETE;
    if (state & transitions)
        powerTransition = true;
    return 0;
}

static void writeTimes(std::FILE* file, const char* metric, Times& times) {
    std::sort(times.begin(), times.end());
    const auto percentile = [&times](unsigned int percent) {
        return times[(times.size() * percent + 99) / 100 - 1];
    };
    std::fprintf(file, "%s,us,%u,%u,%u,%u,\n", metric,
                 percentile(50), percentile(95), percentile(99), times.back());
}

static bool saveCapture() {
    const auto freeBytes = sceKernelTotalFreeMemSize();
    const auto largestBlock = sceKernelMaxFreeMemSize();
    const auto cpuMHz = scePowerGetCpuClockFrequencyInt();
    const char* path = capture.loaded ? "jkbench-load.csv" : "jkbench-base.csv";
    std::FILE* file = std::fopen(path, "w");
    if (!file)
        return false;

    std::fputs("metric,unit,p50,p95,p99,max,value\n", file);
    writeTimes(file, "cpu_submit", capture.submit);
    writeTimes(file, "ge_sync_wait", capture.geWait);
    writeTimes(file, "vblank_wait_and_swap", capture.presentWait);
    writeTimes(file, "swap_interval", capture.interval);
    std::fprintf(file, "samples,frames,,,,,%u\nextra_sprites,sprites,,,,,%u\n"
                       "missed_vblanks,pulses,,,,,%llu\nmax_gu_list,bytes,,,,,%u\n"
                       "free_memory,bytes,,,,,%u\nlargest_free_block,bytes,,,,,%u\n"
                       "cpu_clock,MHz,,,,,%d\n",
                 capture.count, capture.loaded ? extraSprites : 0,
                 capture.missedVblanks, capture.maxListBytes,
                 static_cast<unsigned int>(freeBytes),
                 static_cast<unsigned int>(largestBlock), cpuMHz);
    const bool written = std::ferror(file) == 0;
    return std::fclose(file) == 0 && written;
}

int main() {
    const int exitId = sceKernelCreateCallback("JKBench exit", exitCallback, nullptr);
    if (exitId >= 0)
        sceKernelRegisterExitCallback(exitId);
    const int powerId = sceKernelCreateCallback("JKBench power", powerCallback, nullptr);
    const int powerSlot = powerId < 0 ? powerId : scePowerRegisterCallback(-1, powerId);

    gu::init(list);

    unsigned int frame = 0;
    unsigned int previousButtons = 0;
    unsigned int statusColor = 0;

    while (true) {
        sceKernelCheckCallback();
        SceCtrlData pad{};
        sceCtrlPeekBufferPositive(&pad, 1);

        if (exitRequested || (pad.Buttons & PSP_CTRL_START))
            break;

        const unsigned int pressed = pad.Buttons & ~previousButtons;
        previousButtons = pad.Buttons;
        if (!capture.active && (pressed & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE))) {
            capture.warmup = warmupFrames;
            capture.count = 0;
            capture.maxListBytes = 0;
            capture.missedVblanks = 0;
            capture.active = true;
            capture.loaded = (pressed & PSP_CTRL_CIRCLE) != 0;
            powerTransition = false;
            statusColor = 0xffffffff;
        }

        const auto submitStart = capture.active ? sceKernelGetSystemTimeWide() : 0;
        sceGuStart(GU_DIRECT, list);

        sceGuClearColor(0xff302018);
        sceGuClear(GU_COLOR_BUFFER_BIT);

        gu::rectangle(0, 248, 480, 24, 0xff527544);
        gu::rectangle(40, 195, 130, 12, 0xff888888);
        gu::rectangle(210, 135, 110, 12, 0xff888888);
        gu::rectangle(350, 75, 100, 12, 0xff888888);

        int phase = frame % 840;
        int x = phase < 420 ? phase : 840-phase;

        gu::rectangle(16+x, 220, 24, 28, 0xff70c8ff);

        if (capture.active && capture.loaded) {
            for (unsigned int i = 0; i < extraSprites; ++i) {
                const int spriteX = (i % 16) * 29;
                const int spriteY = 36 + (i / 16) * 23;
                gu::rectangle(spriteX, spriteY, 24, 18, 0xffa06040);
            }
        }
        if (statusColor)
            gu::rectangle(6, 6, 8, 8, statusColor);

        const auto listBytes = static_cast<unsigned int>(sceGuFinish());
        const auto submitEnd = capture.active ? sceKernelGetSystemTimeWide() : 0;
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
        const auto geEnd = capture.active ? sceKernelGetSystemTimeWide() : 0;
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();

        if (capture.active) {
            const auto presented = sceKernelGetSystemTimeWide();
            const auto vblank = sceDisplayGetVcount();
            sceKernelCheckCallback();
            if (exitRequested)
                break;
            if (powerTransition) {
                capture.active = false;
                statusColor = 0xff2020ff;
            } else if (capture.warmup > 0) {
                --capture.warmup;
            } else {
                const auto i = capture.count++;
                capture.submit[i] = submitEnd - submitStart;
                capture.geWait[i] = geEnd - submitEnd;
                capture.presentWait[i] = presented - geEnd;
                capture.interval[i] = presented - capture.previousPresent;
                const auto pulses = vblank - capture.previousVblank;
                if (pulses > 1)
                    capture.missedVblanks += pulses - 1;
                capture.maxListBytes = std::max(capture.maxListBytes, listBytes);
                if (capture.count == sampleFrames) {
                    capture.active = false;
                    statusColor = saveCapture() ? 0xff20ff20 : 0xff2020ff;
                }
            }
            capture.previousPresent = presented;
            capture.previousVblank = vblank;
        }

        ++frame;
    }

    if (powerSlot >= 0)
        scePowerUnregisterCallback(powerSlot);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
