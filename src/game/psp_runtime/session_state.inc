// Private implementation fragment. Included once inside psp_main.cpp's anonymous namespace.
// Keep include order; shared state has translation-unit lifetime.
// Session state, resources and platform callbacks.

static bool airSave16=false, flightBlocked17=false;
static bool switchError15=false;
static experience13::Practice practice13;
static experience13::Replay replay13;
static experience13::Battery batteryState;
static int batteryPercent=-1;
static hud252::Fps fps252;
static bool hudPreview252=false;
static unsigned titlePress252=0; static bool titlePressed252=false;
static unsigned titleFrames14=0, titlePromptTicks211=0, menuTicks202=0, introAge202=0, pauseAge203=60;
static bool saveBlocked14=false, saveRecovered14=false, optionsError14=false;
static game_settings::Config gameSettings;
static game_settings::Store settingsStore;

static bool adjustGameOption(int direction, CampaignMusic& music, int& stableClockFrames) {
    using Menu = experience13::Menu;
    switch (menu13.optionIndex()) {
    case Menu::MusicVolume:
        gameSettings.adjust(gameSettings.music, direction);
        menu13.music = gameSettings.music > 0;
        music.setVolume(gameSettings.music);
        return true;
    case Menu::SoundVolume:
        gameSettings.adjust(gameSettings.sfx, direction);
        menu13.sfx = gameSettings.sfx > 0;
        return true;
    case Menu::BatteryIndicator:
        gameSettings.battery = !gameSettings.battery;
        return true;
    case Menu::ExperimentalClock:
        if (!menu13.experimentalClock)
            return false;
        gameSettings.eco = menu13.eco = !menu13.eco;
        stableClockFrames = 0;
        return true;
    case Menu::ProgressIndicator:
        gameSettings.progress = ui20::adjusted(gameSettings.progress, direction);
        return true;
    case Menu::ParallaxMotion:
        gameSettings.parallax = !gameSettings.parallax;
        return true;
    case Menu::Language:
        gameSettings.spanish = !gameSettings.spanish;
        return true;
    case Menu::FrameRateIndicator:
        gameSettings.fps = !gameSettings.fps;
        fps252.reset();
        return true;
    case Menu::TimerDisplay:
        gameSettings.timer = unsigned((int(gameSettings.timer) + 3 + direction) % 3);
        return true;
    default:
        if (menu13.page != Menu::Controls || menu13.selected >= 3)
            return false;
        gameSettings.adjustControl(menu13.selected, direction);
        return true;
    }
}

static const ui20::Data* uiFonts201 = nullptr;
static const char* tr(const char* en, const char* es) {
    return ui20::translate(gameSettings.spanish, en, es);
}
static constexpr unsigned face14[]={PSP_CTRL_CROSS,PSP_CTRL_SQUARE,PSP_CTRL_TRIANGLE,PSP_CTRL_CIRCLE};
static unsigned map14(unsigned raw){
    // Dual-jump consumes two face buttons. Practice replay remains available
    // with R+Circle (record) or L+R+Circle (playback).
    return gameSettings.mapButtons(raw,face14,practice13.active&&(raw&PSP_CTRL_RTRIGGER),practice13.active);
}

static unsigned cacheRooms13=2;
static feedback10::Trace trace10;
static bool saved10=false, saveError10=false;
static constexpr int sfxSamples10=12288;
alignas(64) static std::int16_t sfx10[4*sfxSamples10];
static constexpr unsigned titleSamples257=43264; // 43218 original samples, aligned to 64.
alignas(64) static std::int16_t titleHit256[titleSamples257];
static bool titleHitReady256=false;
// Small shared immutable PCM cue, at most 32 KiB; no frame allocation.
static constexpr unsigned speechCapacity275=16384;
alignas(64) static int16_t speechPcm275[speechCapacity275];
alignas(64) static uint32_t flyArt256[4][256*128];
static bool flyReady256[4]{};
alignas(64) static std::uint16_t particles10[256*32];
static bool hasSfx10=false, hasParticles10=false;

alignas(64) static std::uint16_t uiChrome203[64*64];
static bool hasChrome203=false;
static bool profile11=false;
static bool slopeFidelity022=false;
static controls11::LocationIntro location11;
static platformer::Terrain12 terrain12;


int requestExit(int, int, void*) {
    exitRequested = true;
    return 0;
}

int onPower(int, int state, void*) {
    constexpr auto transitions = PSP_POWER_CB_SUSPENDING | PSP_POWER_CB_STANDBY
                               | PSP_POWER_CB_RESUMING | PSP_POWER_CB_RESUME_COMPLETE;
    if (state & transitions) powerEvents13.fetch_or(unsigned(state));
    return 0;
}

struct RuntimeAssets {
    assets::Pack pack;
    RoomStream rooms;
};

#if JK_EMBED_DEMO
bool readBuiltin(void*, std::uint32_t offset, void* destination, std::size_t bytes) {
    const auto size=std::uintptr_t(_binary_jumpkinglet_demo_pack_end)-std::uintptr_t(_binary_jumpkinglet_demo_pack_start);
    if(offset>size||bytes>size-offset)return false;
    std::memcpy(destination, _binary_jumpkinglet_demo_pack_start + offset, bytes);
    return true;
}
#endif

