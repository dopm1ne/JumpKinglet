#include "abandon_run.hpp"
#ifndef JK_DEV_TOOLS
#define JK_DEV_TOOLS 0
#endif
#if JK_DEV_TOOLS
#include "developer_panel.hpp"
#include "psp_developer_center.hpp"
#endif
#ifndef JK_EMBED_DEMO
#define JK_EMBED_DEMO 0
#endif
#include "outfits.hpp"
#include "hardware_capture.hpp"
#include "psp_frame_capture.hpp"
#include "screenshot_png.hpp"
#include <sys/stat.h>
#include "psp_sidecar_io.hpp"
#include "performance_probe.hpp"
#include "performance_profile.hpp"
#include "render_policy.hpp"
#include "texture_palette.hpp"
#include "clut_stream.hpp"
#include "runtime_budget.hpp"
#include "streaming_budget.hpp"
#include "campaign_content.hpp"
#include "automated_diagnostics.hpp"
#include "reference_replay.hpp"
#include "reference_audit.hpp"
#include "diagnostic_report_io.hpp"
#include "physics_probes.hpp"
#include <pspge.h>
#include <pspdmac.h>
#include "parallax_stream.hpp"
#include "gameplay_presentation.hpp"
#include "character_animation.hpp"
#include "victory_presentation.hpp"
#include "cinematic_timeline.hpp"
#include "cinematic_credits.hpp"
#include "psp_credits_renderer.hpp"
#include "cinematic_scene.hpp"
#include "cinematic_actor_preview.hpp"
#include "cinematic_wear.hpp"
#include "cinematic_sky_preview.hpp"
#include "special_surfaces.hpp"
#include "gu_renderer.hpp"
#include "gu_sprite_batch.hpp"
#include "psp_viewport.hpp"
#include "psp_effects.hpp"
#include "psp_text_renderer.hpp"
#include "pause_layers.hpp"
#include "runtime_launch.hpp"
#include "psp_menu_details.hpp"
#include "menu_navigation.hpp"
#include "psp_audio_audit.hpp"
#include "psp_ending_renderer.hpp"
#include "asset_pack.hpp"
#include "file_reader.hpp"
#include "checkpoint.hpp"
#include "frame_metrics.hpp"
#include "dialogue.hpp"
#include "raven.hpp"
#include "weather.hpp"
#include "ui_layout.hpp"
#include "menu_layout.hpp"
#include "menu_labels.hpp"
#include "option_rows.hpp"
#include "simulation.hpp"
#include "reference_rules.hpp"
#include "music_stream.hpp"
#include "run_statistics.hpp"
#include "profile_store.hpp"
#include "gameplay_feedback.hpp"
#include "control_profile.hpp"
#include "room_stream.hpp"
#include "save_worker.hpp"
#include "terrain_loader.hpp"
#include "game_session.hpp"
#include "settings.hpp"
#include "hud.hpp"
#include "hud_gutters.hpp"
#include <atomic>

#include <pspaudio.h>
#include <pspctrl.h>
#include <pspdebug.h>
#include <psppower.h>
#include <pspuser.h>
#include <cerrno>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <new>
#include <optional>
#include <unistd.h>

PSP_MODULE_INFO("JumpKinglet", 0, JUMPKINGLET_MAJOR, JUMPKINGLET_MINOR);
[[gnu::used]] static const char releaseId[] = "JUMPKINGLET_RELEASE=" JUMPKINGLET_VERSION;

#if JK_EMBED_DEMO
extern const unsigned char _binary_jumpkinglet_demo_pack_start[];
extern const unsigned char _binary_jumpkinglet_demo_pack_end[];
#endif
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_HEAP_SIZE_KB(256);

namespace {

using psp_viewport::screenHeight;
using psp_viewport::screenPixels;
using psp_viewport::roomScreenWidth;
using psp_viewport::screenLeft;
constexpr unsigned int maxCatchup = 4;
alignas(64) unsigned int list[16384];

bool exitRequested;
bool powerTransition;
static std::atomic<unsigned> powerEvents13{0};
static experience13::Menu menu13;
static Hardware16 hardware16;
#include "psp_runtime/diagnostic_state.inc"

#include "../render/psp_runtime/texture_residency.inc"

#include "psp_runtime/session_state.inc"

#include "../render/psp_runtime/scene.inc"

#include "../render/psp_runtime/text_and_dialogue.inc"

#include "../render/psp_runtime/menus.inc"

#include "../render/psp_runtime/frame.inc"

// Compatibility adapters keep all existing diagnostic call sites unchanged.
#if JK_DEV_TOOLS
static uint32_t frameHash212(){
    return psp_capture::frameHash(list,screenLeft,roomScreenWidth);
}
#endif
static bool capture233(const char* path){
    return psp_capture::writeRgb565(list,path);
}

#if JK_DEV_TOOLS
#include "psp_diagnostic_suites.inc"
#endif

void showPackError() {
    pspDebugScreenInit();
    pspDebugScreenPuts(tr("Could not load the campaign. Press START to exit.", "Error al cargar la campana. Pulsa START para salir."));
    while (!exitRequested) {
        sceKernelCheckCallback();
        SceCtrlData pad{};
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START)
            break;
        sceDisplayWaitVblankStart();
    }
}

} // namespace

int main() {
    const int exitId = sceKernelCreateCallback("JumpKinglet exit", requestExit, nullptr);
    if (exitId >= 0)
        sceKernelRegisterExitCallback(exitId);
    const int powerId = sceKernelCreateCallback("JumpKinglet power", onPower, nullptr);
    const int powerSlot = powerId < 0 ? powerId : scePowerRegisterCallback(-1, powerId);

    const auto launch=runtime_launch::resolve(JK_DEV_TOOLS,[](const char* path){return access(path,R_OK)==0;});
    const bool autoDiagnostic221=launch.diagnostic;
    const bool hybridRequested=launch.hybrid;
    const bool integratedRequested=launch.integrated;
    endingVramEnabled=launch.endingVram;
    diag222=autoDiagnostic221;diagStart222=sceKernelGetSystemTimeWide();mark222("main","begin");
    #if JK_EMBED_DEMO
    int campaign = 0;
    bool externalRequested210=false;
    int packFile = open("jumpkinglet.pack", O_RDONLY);
    if (packFile < 0 && errno == ENOENT)
        packFile = open("ledge.pack", O_RDONLY);
    if (packFile >= 0) campaign = -1;
    else {
        const int config = open("data/default-campaign.txt", O_RDONLY);
        if (config >= 0) {
            char digit=0;
            const auto got=read(config,&digit,1);
            close(config);
            externalRequested210=true;
            if (got==1 && digit>='1' && digit<='8') {
                char path[32];
                std::snprintf(path,sizeof(path),"data/campaign-%c.pack",digit);
                packFile=open(path,O_RDONLY);
                if(packFile>=0) campaign=digit-'0';
            }
        }
    }
    const auto builtinSize = std::uintptr_t(_binary_jumpkinglet_demo_pack_end) -
                             std::uintptr_t(_binary_jumpkinglet_demo_pack_start);
    const assets::Reader builtin{nullptr, readBuiltin, std::uint32_t(builtinSize)};
    #else
    int campaign=4;
    bool externalRequested210=true;
    int packFile=open("data/campaign-4.pack",O_RDONLY);
    const assets::Reader builtin{};
    #endif

    const auto block = sceKernelAllocPartitionMemory(2, "JumpKinglet assets", PSP_SMEM_Low,
                                                     sizeof(RuntimeAssets), nullptr);
    RuntimeAssets* content = nullptr;
    if (block >= 0) {
        auto* address = sceKernelGetBlockHeadAddr(block);
        if (address && std::uintptr_t(address) % alignof(RuntimeAssets) == 0)
            content = new (address) RuntimeAssets;
    }
    bool hasForeground = false;
    if(content){content->rooms.init();cacheRooms13=content->rooms.capacity();}
    const auto load = [&](int file) {
        if (!content || (!JK_EMBED_DEMO && file<0))
            return false;
        content->rooms.clear();
        auto source = builtin;
        if (file >= 0) {
            const auto size = lseek(file, 0, SEEK_END);
            if (size <= 0 || size > INT32_MAX)
                return false;
            source = {&file, resources::readExactAt, std::uint32_t(size)};
        }
        if (!content->pack.load(source))
            return false;
        if(!JK_EMBED_DEMO && (content->pack.world.roomCount!=43 || !controls11::originalSprites(content->pack)))return false;
        hasForeground = false;
        for (int room=0;room<content->pack.world.roomCount;++room)
            hasForeground |= content->pack.roomInfo[room].foreground != 0;
        if (file >= 0)
            content->pack.reader.context = &packFile;
        #if JK_EMBED_DEMO
        else if (!content->pack.richSprites)
            std::strcpy(content->pack.title, "DEMO CC0");
        #endif
        content->rooms.clear();
        sceKernelDcacheWritebackRange(content->pack.atlas.data(), content->pack.atlasBytes());
        sceKernelDcacheWritebackRange(content->pack.sounds.data(), sizeof(content->pack.sounds));
        return true;
    };
    bool failed = (externalRequested210&&packFile<0) || !load(packFile);
    if(failed){FILE* status=std::fopen("jk-diag257-startup.txt","w");if(status){std::fprintf(status,"campaign=%d external_requested=%d pack_open=%d asset_memory=%d stage=pack_load\n",campaign,int(externalRequested210),int(packFile>=0),int(content!=nullptr));std::fclose(status);}}
    const bool startupWarning = failed && packFile >= 0;
    if (startupWarning && !externalRequested210) {
        close(packFile);
        packFile = -1;
        campaign = 0;
        failed = !load(packFile);
    }
    if(!failed&&campaign==4){
        content->rooms.setPrefetchFile(content->pack,"data/campaign-4.pack");
        scroll19.init();
    }
    if(!failed) terrain_loader12::load(campaign,content->pack.world,content->pack.spawn,terrain12);
    if(!failed&&access("data/gameplay254.txt",R_OK)==0){
        auto& w=content->pack.world;FILE* ref=std::fopen("data/reference253.bin","rb");replay253::Header h{};
        const bool refOK=ref&&replay253::header(ref,h,referenceTerrain253);
        referenceTerrainReady253=refOK;
        if(campaign!=4||w.roomCount!=43||!w.terrain12||!refOK){failed=true;FILE* status=std::fopen("jk-diag257-startup.txt","w");if(status){std::fprintf(status,"stage=reference_preflight campaign=%d rooms=%d terrain=%d reference_open=%d reference_valid=%d\n",campaign,w.roomCount,int(w.terrain12!=nullptr),int(ref!=nullptr),int(refOK));std::fclose(status);}}
        if(ref)std::fclose(ref);
        if(!failed){
            for(int k=7;k<platformer::Terrain12::Count;++k)referenceTerrain253.rows[k]=w.terrain12->rows[k];
            w.terrain12=&referenceTerrain253;w.parity253=true;w.slopeFidelity022=true;w.rows=referenceTerrain253.rows[0].data();
            auto& p=content->pack.spawn;p.x-=platformer::unit;p.y-=2*platformer::unit;
            if(!platformer::validSpawn(w,p.x/platformer::unit,p.y/platformer::unit)){failed=true;FILE* status=std::fopen("jk-diag257-startup.txt","w");if(status){std::fprintf(status,"stage=candidate_spawn_invalid\n");std::fclose(status);}}
            else play254=true;
        }
        FILE* status=std::fopen("jk-diag254-play.txt","w");if(status){std::fprintf(status,"%s\n",play254?"candidate 18x26; reference masks; isolated saves":"blocked: invalid reference or spawn");std::fclose(status);}
    }
#if JK_DEV_TOOLS
    dev.enabled=play254 && !autoDiagnostic221 && access("data/developer255.txt",R_OK)==0;
#endif
    settingsStore.load(gameSettings);optionsError14=settingsStore.blocked();
    menu13.experimentalClock=JK_DEV_TOOLS;
    // Preserve the on-disk options ABI; never activate a legacy Eco setting
    // in a production build.
    menu13.eco=menu13.experimentalClock&&gameSettings.eco;
    menu13.music=gameSettings.music>0;menu13.sfx=gameSettings.sfx>0;
    const int audioChannel = failed ? -1 :
        sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, assets::soundSamples, PSP_AUDIO_FORMAT_MONO);
    hasSfx10=!failed && readUi("data/king-sfx10.pcm",sfx10,sizeof(sfx10));
    hasParticles10=!failed && readUi("data/jump-particles10.rgba4444",particles10,sizeof(particles10));
    const int sfxChannel10=hasSfx10?sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,sfxSamples10,PSP_AUDIO_FORMAT_MONO):-1;
    const int sfxChannelAlt10=sfxChannel10>=0?sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,sfxSamples10,PSP_AUDIO_FORMAT_MONO):-1;
    titleHitReady256=!failed&&readUi("data/title-hit257.pcm",titleHit256,sizeof(titleHit256));
    const int titleChannel256=titleHitReady256?sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,titleSamples257,PSP_AUDIO_FORMAT_MONO):-1;
    auto titleSound256=[&](){int rc=-1;if(titleChannel256>=0&&gameSettings.sfx>0&&sceAudioGetChannelRestLen(titleChannel256)<=0){sceKernelDcacheWritebackRange(titleHit256,sizeof(titleHit256));rc=sceAudioOutput(titleChannel256,PSP_AUDIO_VOLUME_MAX*gameSettings.sfx/100,titleHit256);}return rc;};
    unsigned speechSamples275=0;
    if(!failed){
        int fd=open("data/talking275.pcm",O_RDONLY);
        if(fd>=0){const auto bytes=lseek(fd,0,SEEK_END);close(fd);
            if(bytes>0&&bytes<=int(sizeof(speechPcm275))&&bytes%128==0&&readUi("data/talking275.pcm",speechPcm275,size_t(bytes)))speechSamples275=unsigned(bytes/2);
        }
    }
    int speechChannels275[2]{-1,-1};
    if(speechSamples275)for(auto& ch:speechChannels275)ch=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,speechSamples275,PSP_AUDIO_FORMAT_MONO);
    auto speak275=[&](){
        if(!gameSettings.sfx)return -1;
        for(int ch:speechChannels275)if(ch>=0&&sceAudioGetChannelRestLen(ch)<=0)return sceAudioOutput(ch,PSP_AUDIO_VOLUME_MAX*gameSettings.sfx/100,speechPcm275);
        return -1;
    };
    auto playSfx10=[&](int id){for(int ch:{sfxChannel10,sfxChannelAlt10})if(ch>=0&&sceAudioGetChannelRestLen(ch)<=0){sceAudioOutput(ch,PSP_AUDIO_VOLUME_MAX*gameSettings.sfx/100,sfx10+id*sfxSamples10);return;}};
    platformer::Player spawn = !failed ? content->pack.spawn : platformer::Player{};
    platformer::Player player = spawn;
    std::optional<checkpoint::Store> checkpoints;
    if (!autoDiagnostic221 && !failed && packFile < 0 && gameSettings.profile==0) {
        checkpoints.emplace(content->pack.world);
        checkpoints->restore(player);
    }
    checkpoint::Position lastRest{player.x / platformer::unit, player.y / platformer::unit};
    session10::Store runStore;
    session09::Stats stats;
    if (!autoDiagnostic221 && !failed) saved10=runStore.load(campaign,content->pack.world,spawn,player,stats,gameSettings.profile);
    if(saved10&&polish256::completed(stats)){saved10=false;player=spawn;checkpoints.reset();}
    lastRest={player.x/platformer::unit,player.y/platformer::unit};
    bool noclip=false, showStats=false;
    checkpoint::Position classicRest13=lastRest;
    static SaveWorker12 saver;
    saver.init(runStore); saver.reset(saved10);saveBlocked14=runStore.blocked;saveRecovered14=runStore.recovered;
    bool classicStarted14=saved10;
    bool settingsDirty=false;
    auto persistSettings=[&](){if(settingsDirty){optionsError14=!settingsStore.save(gameSettings);settingsDirty=optionsError14;}};
    auto saveRun=[&](){if(autoDiagnostic221||noclip||practice13.active||saveBlocked14||!classicStarted14)return false;saver.request(content->pack.world,player,stats);return true;};
    int savedRoom = platformer::roomOf(player);
    bool savePending = false;
    const int legacyFd11=open("data/legacy-controls11.txt",O_RDONLY);
    const bool legacy11=legacyFd11>=0; if(legacy11) close(legacyFd11);
    auto setProfile11=[&](){profile11=!legacy11 && controls11::compatible(content->pack.world) && controls11::originalSprites(content->pack);location11={};};
    const auto restoreLocation = [&]() {
        location11={};
        location11.highestUnlock=int((stats.awards & dialogue20::progressMask) >> 16);
        location11.notifyKnown=true;
    };
    if(!failed) {setProfile11();restoreLocation();}
    AnimationPlayer animation;
    animation18::JumpGate jumpGate18;
    Dust dust;
    bool menu = true;
    static CampaignMusic music;music.setVolume(gameSettings.music);
    if(launch.buffered)music.enableBuffered();
    Diagnostics diagnostics;
    const int originalClock13=scePowerGetCpuClockFrequencyInt();
    int clock13=originalClock13, stableClockFrames=0; unsigned batteryPollFrames=119;
    if(access("data/menu13.music.pcm",R_OK)==0 || access("data/menu13.music.jka",R_OK)==0)music.menu();
    bool campaignError = startupWarning;
    int activeMusicZone=-2;
    std::array<unsigned char,64> zones{};
    auto loadZones=[&](){zones.fill(0);activeMusicZone=-2;if(campaign<1)return;char path[64];std::snprintf(path,sizeof(path),"data/campaign-%d.zones",campaign);int f=open(path,O_RDONLY);if(f>=0){if(read(f,zones.data(),zones.size())!=int(zones.size()))zones.fill(0);close(f);}};
    loadZones();
    auto updateMusic=[&](bool force){int screen=content->pack.world.roomCount-1-platformer::roomOf(player);int zone=screen>=0&&screen<64?zones[screen]:0;if(force||zone!=activeMusicZone){music.start(campaign,zone);activeMusicZone=zone;}};
    const assets::Npc* talking = nullptr;
    const auto advance = [&](platformer::Input input) {
        if(ending232.active)return;
        if(practice13.active){if(replay13.playing){if(!replay13.next(input))return;}else replay13.add(input);}
        location11.notifyKnown=true;
        const auto oldPlayer=player;
        const bool grounded = player.grounded;
        const bool charged = player.charge > 0;
        const int lastX = player.x;
        const int lastY = player.y;
        const int lastVy = player.vy;
        auto simulationWorld=content->pack.world;
        simulationWorld.controlProfile11=profile11;
        simulationWorld.slopeFidelity022=slopeFidelity022;
        simulationWorld.tick12=stats.ticks;
        platformer::step(player, input, simulationWorld);
        if(content->pack.world.roomCount==43 && controls11::originalSprites(content->pack))
            location11.tick(43-platformer::roomOf(player),player.grounded);
        session09::update(stats,oldPlayer,player,spawn);
#if JK_DEV_TOOLS
        if(play254&&!practice13.active&&!noclip&&(stats.ticks==1||platformer::roomOf(oldPlayer)!=platformer::roomOf(player))){
            const char* path=dev.enabled?"jk-dev255-route.csv":"jk-diag254-route.csv";bool fresh=access(path,F_OK)!=0;FILE* log=std::fopen(path,"a");
            if(log){if(fresh)std::fprintf(log,"tick,profile,from_screen,to_screen,x_q8,y_q8,grounded,best\n");std::fprintf(log,"%u,%d,%d,%d,%d,%d,%d,%u\n",unsigned(stats.ticks),int(gameSettings.profile),43-platformer::roomOf(oldPlayer),43-platformer::roomOf(player),player.x,player.y,int(player.grounded),unsigned(stats.best));std::fclose(log);}
        }
#endif
        if(campaign==4&&content->pack.world.roomCount==43&&controls11::originalSprites(content->pack)&&!practice13.active&&!noclip&&!polish256::completed(stats)&&fidelity022::endingEligible(42-platformer::roomOf(player),(player.x+platformer::width253(content->pack.world)/2)/platformer::unit,player.grounded)){
            ending232.begin(observedEndingReady259()&&outfit251::observedEndingCompatible(stats,gameSettings.disabledOutfits,availableEndingWear291()));victorySaveError240=false;if(endingMusic240)music.start(4,23);savePending=true;location11.dismiss();conversation20={};talking=nullptr;
        }
        if(practice13.active)stats.awards &= ~7u;
        if (npcData20) {
            using namespace platformer;
            const int room = roomOf(player);
            const int previousQuote255=conversation20.quote;
            const auto previousFlags275=stats.awards;
            const unsigned previousPage275=conversation20.page,previousReveal275=conversation20.revealed(*npcData20);
            conversation20.tick(*npcData20, 43 - room, player.x / unit,
                player.y / unit - room * roomHeight, width253(content->pack.world) / unit, height253(content->pack.world) / unit,
                stats.awards, stats.ticks,gameSettings.spanish);
            savePending |= ((previousFlags275^stats.awards)&~dialogue20::progressMask)!=0;
            if(speechSamples275&&conversation20.active>=0&&conversation20.quote==previousQuote255&&conversation20.page==previousPage275){
                const char* line=conversation20.text(*npcData20,gameSettings.spanish);
                const unsigned revealed=conversation20.revealed(*npcData20);
                if(line&&revealed>previousReveal275&&revealed<=std::strlen(line)&&line[revealed-1]!=' '&&line[revealed-1]!='\n')speak275();
            }
#if JK_DEV_TOOLS
            if(dev.enabled&&conversation20.quote!=previousQuote255){char event[48];std::snprintf(event,sizeof(event),"npc_%d_quote_%d",conversation20.active,conversation20.quote);devLog(event,"natural_trigger",content->pack.world,player,stats);}
#endif
            const unsigned screen=43-room;
            ravenFlight210.tick(screen,stats.awards);
            const unsigned oldStage=(stats.awards&dialogue20::ravenMask)>>26;
            const bool picked276=dialogue20::tickRing(*npcData20,screen,player.x/unit,player.y/unit-room*roomHeight,width253(content->pack.world)/unit,height253(content->pack.world)/unit,stats.awards);
            const bool changed=dialogue20::tickRaven(*npcData20, screen, player.x / unit,
                player.y / unit - room * roomHeight, width253(content->pack.world) / unit, height253(content->pack.world) / unit, stats.awards);
            if(changed && hasRaven210 && oldStage<dialogue20::ravenCount)
                ravenFlight210.begin(oldStage,npcData20->perches[oldStage]);
#if JK_DEV_TOOLS
            if(dev.enabled&&changed)devLog("raven","natural_trigger",content->pack.world,player,stats);
#endif
            savePending |= changed||picked276;
        }
        if(hasSpecial15 && content->pack.world.roomCount==43 && controls11::originalSprites(content->pack)){auto prior=stats.inventory;stats.inventory=special15::discover(specialArt15,player,43-platformer::roomOf(player),prior);if(prior!=stats.inventory)savePending=true;}
        const bool landed = !grounded && player.grounded;
        bool bumped=!grounded&&!player.grounded&&oldPlayer.vx&&player.vx&&((oldPlayer.vx<0)!=(player.vx<0));
        animation.advance(player, content->pack, lastX, landed,bumped);
        if(profile11&&player.grounded&&!player.recovery&&input.left!=input.right)animation.left=input.left;
        trace10.add(player,input,int(animation.state),int(selectedFrame15(content->pack,player,animation)),int(animation.ticks),int(animation.left));
        savePending |= landed || platformer::roomOf(oldPlayer)!=platformer::roomOf(player) || (stats.ticks%300==0 && (oldPlayer.x!=player.x||oldPlayer.y!=player.y));
        if (dust.age < 14)
            ++dust.age;
        int sound = -1;
        if (grounded && !player.grounded && player.vy<0 && (charged || (profile11 && input.jump)))
            sound = assets::Jump;
        else if (landed)
            sound = assets::Land;
        else if (!player.grounded && lastVy <= 0 && player.vy > 0 && content->pack.dropSound)
            sound = assets::Drop;
        if (player.grounded) {
            const checkpoint::Position rest{player.x / platformer::unit, player.y / platformer::unit};
            if (platformer::validSpawn(content->pack.world, rest.x, rest.y)) {
                lastRest = rest;
                savePending |= platformer::roomOf(player) != savedRoom;
            }
        }
        if (menu13.sfx && hasSfx10 && sfxChannel10>=0 && content->pack.richSprites && content->pack.animations[assets::Idle].frames[0].cell==19) {
            if (sound==assets::Jump) playSfx10(0);
            else if (landed) playSfx10(player.recovery?3:1);
            else if (bumped) playSfx10(2);
        }
        if (sound >= 0) {
            if (sound == assets::Land)
                dust.emit(player.x, player.y, true);
            else if (sound == assets::Jump)
                dust.emit(lastX, lastY, false);
            if (menu13.sfx && audioChannel >= 0 && !(hasSfx10 && sfxChannel10>=0 && content->pack.richSprites && content->pack.animations[assets::Idle].frames[0].cell==19))
                sceAudioOutput(audioChannel, PSP_AUDIO_VOLUME_MAX*gameSettings.sfx/100,
                               content->pack.sounds.data() + sound * assets::soundSamples);
        }
    };

    SceUID dialogueBlock20 = -1, weatherBlock20 = -1, fontsBlock201 = -1;
    // Opt-in only. Numeric diagnostic overrides and baseline installations
    // remain unchanged when the explicit hybrid marker is absent.
    render_policy::Hybrid hybridPolicy;
    unsigned hybridFrames[3]{}, hybridFallbacks=0;
    const bool guStarted = !failed;
    if (guStarted) {
        gu::init(list);vram212.init(sceGeEdramGetAddr(),sceGeEdramGetSize());
        // Optional per-install experiment; absent/invalid file selects original renderer.
        if(FILE* f=std::fopen("data/perf212-mode.txt","r")){unsigned mode=0;if(std::fscanf(f,"%u",&mode)==1&&(perf212::validMode(mode)||mode==perf233::candidate))perfMode212=mode;std::fclose(f);}
        if(FILE* f=std::fopen("data/motion268-mode.txt","r")){unsigned mode=0;if(std::fscanf(f,"%u",&mode)==1&&mode<=3)motion268=(mode==2&&!JK_DEV_TOOLS)?3:mode;std::fclose(f);}
        slopeFidelity022=play254||access("data/fidelity-slope022.txt",R_OK)==0;
        hasProps14=readUi("data/props14.bin",&props14,sizeof(props14))&&validateProps14();
        hasSpecial15=readUi("data/special15.bin",&specialArt15,sizeof(specialArt15))&&special15::valid(specialArt15);
        water13=readUi("data/water13.bin",&waterArt13,sizeof(waterArt13));snow13=readUi("data/snow13.bin",snowArt13,sizeof(snowArt13));npc13=readUi("data/npc13.bin",&npcArt13,sizeof(npcArt13));
        if(npc13)for(unsigned k=0;k<3;++k){const auto& n=npcArt13.records[k];if(n.screen<1||n.screen>43||n.x>480||n.y>360||!n.w||!n.h||n.count<1||n.count>16||n.lines>3){npc13=false;break;}for(unsigned i=0;i<n.count;++i)if(n.frame[i].u+n.w>256||n.frame[i].v+n.h>128||!n.frame[i].ticks){npc13=false;break;}for(unsigned i=0;i<n.lines;++i)if(!assets::validText(n.text[i],28))npc13=false;npcDialog13[k].x=n.x;npcDialog13[k].y=n.y;npcDialog13[k].lines=n.lines;std::memcpy(npcDialog13[k].text,n.text,sizeof(n.text));}
        if (campaign == 4 && content->pack.world.roomCount == 43 &&
            controls11::originalSprites(content->pack)) {
            npcData20 = loadSidecar20("data/dialogue201.bin", dialogueBlock20, dialogue20::valid);
            if (!npcData20)
                npcData20 = loadSidecar20("data/dialogue20.bin", dialogueBlock20, dialogue20::valid);
            weatherData20 = loadSidecar20("data/weather20.bin", weatherBlock20, weather20::valid);
            hasRaven210=readUi("data/raven210.bin",ravenArt210,sizeof(ravenArt210));
            endingArt240=readUi("data/ending240.rgba8888",endingAtlas240,sizeof(endingAtlas240));
            const char* outfitNames[]={"cap","crown","shoes"};for(unsigned i=0;i<3;++i){char f[96];std::snprintf(f,sizeof(f),"data/outfit251-%s.rgba8888",outfitNames[i]);outfitReady251[i]=readUi(f,outfitArt251[i],sizeof(outfitArt251[i]));std::snprintf(f,sizeof(f),"data/ending251-%s.rgba8888",outfitNames[i]);endingOutfitReady251[i]=readUi(f,endingOutfit251[i],sizeof(endingOutfit251[i]));}
            endingMusic240=access("data/campaign-4-zone-23.jka",R_OK)==0;
            const char* names256[]={"base","cap","crown","shoes"};for(unsigned i=0;i<4;++i){char f[96];std::snprintf(f,sizeof(f),"data/flying256-%s.rgba8888",names256[i]);flyReady256[i]=readUi(f,flyArt256[i],sizeof(flyArt256[i]));}
        }
        uiFonts201=loadSidecar20("data/ui201.bin",fontsBlock201,ui20::valid);
        if(campaign==4&&content->pack.world.roomCount==43&&controls11::originalSprites(content->pack)&&access("data/ending-integration259.txt",R_OK)==0){
            constexpr unsigned budget=sizeof(cinematic257::preview::Data)+sizeof(cinematic257::sky::Data)+512*1024;
            if(unsigned(sceKernelTotalFreeMemSize())>=budget){
                liveActor259=loadSidecar20("data/ending257-preview.bin",liveActorBlock259,cinematic257::preview::valid);
                if(liveActor259)liveSky259=loadSidecar20("data/ending258-sky.bin",liveSkyBlock259,cinematic257::sky::valid);
            }
            if(!observedEndingReady259()){
                if(liveActorBlock259>=0)sceKernelFreePartitionMemory(liveActorBlock259);
                if(liveSkyBlock259>=0)sceKernelFreePartitionMemory(liveSkyBlock259);
                liveActorBlock259=liveSkyBlock259=-1;liveActor259=nullptr;liveSky259=nullptr;
            }
            // Optional immutable atlas; retain a 3 MiB reserve for subsequent
            // stream and runtime allocations. Never allocate on victory/frame.
            constexpr unsigned wearBudget=sizeof(cinematic_wear::Data)+3u*1024u*1024u;
            const bool wearFile=access("data/ending291-wear.bin",R_OK)==0;
            if(observedEndingReady259()&&wearFile&&unsigned(sceKernelTotalFreeMemSize())>=wearBudget){
                liveWear291=loadSidecar20("data/ending291-wear.bin",liveWearBlock291,cinematic_wear::valid);
                if(liveWear291&&!cinematic_wear::matches(*liveWear291,*liveActor259)){
                    sceKernelFreePartitionMemory(liveWearBlock291);liveWearBlock291=-1;liveWear291=nullptr;
                }
            }
            if(diag222){
                if(FILE* wearLog=std::fopen("jk-diag291-wear-resources.csv","w")){
                    std::fprintf(wearLog,"file_present,available_mask,free_bytes,status\n%u,%u,%u,%s\n",unsigned(wearFile),
                        availableEndingWear291(),unsigned(sceKernelTotalFreeMemSize()),
                        liveWear291?"candidate_loaded":wearFile?"blocked_validation_or_budget":"blocked_missing_local_assets");
                    std::fclose(wearLog);
                }
            }
            FILE* status=std::fopen("jk-diag259-ending-resources.csv","w");
            if(status){std::fprintf(status,"ready,actor,sky,status\n%u,%u,%u,%s\n",unsigned(observedEndingReady259()),unsigned(liveActor259!=nullptr),unsigned(liveSky259!=nullptr),observedEndingReady259()?"experimental_enabled":"legacy_fallback");std::fclose(status);}
        }
        hasChrome203=readUi("data/ui-chrome203.bin",uiChrome203,sizeof(uiChrome203));
        hasTitle=readUi("data/title-logo.rgba4444",titleArt,sizeof(titleArt));
        hasFont=readUi("data/ui-font.rgba4444",uiFont,sizeof(uiFont));
        hasSpriteFont11=readUi("data/ui-spritefont11.bin",&spriteFont11,sizeof(spriteFont11));
        if (hasSpriteFont11) for (const auto& g:spriteFont11.glyphs) {
            if (g.x<0 || g.y<0 || g.w<0 || g.h<0 || g.x+g.w>128 || g.y+g.h>256 || g.cx < -64 || g.cx>64 || g.cy < -64 || g.cy>64 || g.left < -32 || g.left>32 || g.body<0 || g.body>64 || g.right < -32 || g.right>32 || g.spacing < -32 || g.spacing>32) { hasSpriteFont11=false; break; }
        }
    }
    platformer::Input previousInput;
    ui202::CaptureChord shoulderCapture203b;
    screenshot::Chord screenshotChord;
    unsigned int previousButtons = 0,previousRaw14=0;
    auto previousRefresh = sceDisplayGetVcount() - 1;
    if(hybridRequested&&!failed)clutRoom231.enablePrefetch();
    if(integratedRequested&&!failed)dmaUpload284=verifyDmaCopy284<4096>();
    #if JK_DEV_TOOLS
    if(dev.enabled&&!failed)devLog("startup","developer_sandbox",content->pack.world,player,stats);
    devcenter::Unlock centerUnlock;
    auto centerContext=[&](){
        const unsigned resources=unsigned(content->pack.world.terrain12!=nullptr)|unsigned(uiFonts201!=nullptr)<<1|
            unsigned(npcData20!=nullptr)<<2|unsigned(observedEndingReady259())<<3|unsigned(availableEndingWear291()!=0)<<4;
        return devcenter::Context{content->pack.world,unsigned(campaign),resources,&music,
            [](void* owner)->devcenter::AudioSnapshot{
                const auto a=static_cast<CampaignMusic*>(owner)->audit260();
                return {a.blocks,a.errors,a.lateSubmit,a.emptyQueue,a.request,a.lastId};
            },list,[](){return exitRequested||powerEvents13.load()!=0;}};
    };
    if(autoDiagnostic221 && !failed && access("data/integrated-audit287.txt",R_OK)==0)
        devcenter::smokeReport(centerContext(),"jk-diag296-developer-center.csv");
    if(autoDiagnostic221 && !failed)
        runDiagnosticSuites(content,campaign,zones,music,hasForeground,stats,
                            sfxChannel10,titleSound256,speechSamples275,
                            speechChannels275,speak275);
    #endif
    // A Memory Stick can still be unavailable during RESUMING. Do not run
    // simulation, demand reads or the mixer against an unready device.
    bool waitingForResume = false;
    uint64_t resumeStarted = 0;
    const auto resumeLog = [&](const char* event, int result) {
        if (FILE* f = std::fopen("jk-release-resume.csv", "a")) {
            std::fprintf(f, "%llu,%s,%d,%d,%d,%u,%d,%u\n",
                static_cast<unsigned long long>(sceKernelGetSystemTimeWide()), event, result,
                player.x, player.y, unsigned(stats.ticks), runStore.slot, unsigned(runStore.seq));
            std::fclose(f);
        }
    };
    const auto reopenCampaign = [&]() -> bool {
        if (packFile < 0) return true;
        char path[64];
        if (campaign >= 1) std::snprintf(path, sizeof(path), "data/campaign-%d.pack", campaign);
        else std::strcpy(path, "jumpkinglet.pack");
        int fresh = -1;
        // Wait for actual successful I/O, rather than assuming a callback means
        // the filesystem is mounted. Bounded retries; never overwrite saves.
        for (unsigned attempt = 0; attempt < 40 && !exitRequested; ++attempt) {
            if (powerEvents13.load() & (PSP_POWER_CB_SUSPENDING | PSP_POWER_CB_STANDBY))
                return false;
            fresh = open(path, O_RDONLY);
            if (fresh < 0 && campaign < 0) fresh = open("ledge.pack", O_RDONLY);
            if (fresh >= 0) {
                unsigned char header[16]{};
                const bool readable = lseek(fresh, 0, SEEK_END) == static_cast<off_t>(content->pack.reader.size)
                    && lseek(fresh, 0, SEEK_SET) == 0 && read(fresh, header, sizeof(header)) == static_cast<int>(sizeof(header));
                if (readable) break;
                close(fresh); fresh = -1;
            }
            sceKernelDelayThreadCB(100000);
        }
        if (fresh < 0) return false;
        // Join the prefetch worker before changing descriptors or invalidating slots.
        content->rooms.setPrefetchFile(content->pack, nullptr);
        scroll19.clear(); clutRoom231.clear(); invalidate233();
        texMode212 = -1; empty230 = {}; cull232 = {};
        close(packFile); packFile = fresh;
        if (campaign == 4) content->rooms.setPrefetchFile(content->pack, path);
        return true;
    };
    if (!autoDiagnostic221 && !failed) {
        resumeLog(saveBlocked14 ? "startup_save_blocked" : saved10 ? "startup_save_loaded" : "startup_no_save", 0);
    }
    while (!failed && !autoDiagnostic221) {
        sceKernelCheckCallback();
        SceCtrlData pad{};
        sceCtrlPeekBufferPositive(&pad, 1);
        if (exitRequested)
            break;

        const unsigned events13=powerEvents13.exchange(0);
        if(hardware16.active&&events13){++hardware16.powerEvents;hardware16.gap();}
        powerTransition=false;
        const bool goingToSleep = (events13 & (PSP_POWER_CB_SUSPENDING | PSP_POWER_CB_STANDBY)) != 0;
        const bool waking = (events13 & PSP_POWER_CB_RESUMING) != 0;
        const bool awake = (events13 & PSP_POWER_CB_RESUME_COMPLETE) != 0;
        if (goingToSleep || waking || awake) {
            waitingForResume=true;
            if (goingToSleep) resumeStarted=0;
            if (goingToSleep && !waking && !awake) {
                // Best-effort durable snapshot before storage sleeps. A failed
                // inactive-slot write leaves the previous valid record intact.
                music.stop();
                if (saveRun()) saver.flush();
                resumeLog("suspend_save", saver.error ? -1 : 0);
            }
            if (waking || awake) resumeStarted=sceKernelGetSystemTimeWide();
        }
        if (waitingForResume) {
            // Some firmware/plugin combinations deliver only RESUMING. The
            // fallback still requires verified readable storage before proceeding.
            if (!awake && (!resumeStarted || sceKernelGetSystemTimeWide()-resumeStarted < 2000000)) {
                sceKernelDelayThreadCB(10000);
                continue;
            }
            if (!reopenCampaign()) {
                if (powerEvents13.load() & (PSP_POWER_CB_SUSPENDING | PSP_POWER_CB_STANDBY)) continue;
                resumeLog("resume_pack_unavailable", -1);
                failed=true; break;
            }
            waitingForResume=false; resumeStarted=0; powerTransition=true;
            music.reopen();
            if(!menu&&ending232.active&&endingMusic240)music.start(4,23);
            else if(menu && menu13.page!=experience13::Menu::Intro && !menu13.pauseBackdrop() && (access("data/menu13.music.jka",R_OK)==0||access("data/menu13.music.pcm",R_OK)==0))music.menu();
            // Never simulate the time spent suspended or replay an old input edge.
            previousRefresh=sceDisplayGetVcount()-1;
            previousRaw14=pad.Buttons; previousButtons=map14(pad.Buttons); previousInput={};
            jumpGate18.arm(player.charge>0); fps252.reset(); diagnostics.resetWindow();
            if (saveRun()) saver.flush();
            resumeLog("resume_reopened", saver.error ? -1 : 0);
        }
        if(++batteryPollFrames>=120){
            batteryPollFrames=0;
            batteryPercent=scePowerGetBatteryLifePercent();
            if(batteryPercent>100)batteryPercent=-1;
            // Keep the existing one-shot protective autosave, but never
            // block the frame loop waiting for disk I/O at low battery.
            if(batteryState.check(batteryPercent,scePowerIsPowerOnline()>0))
                saveRun();
        }
        
        const auto refresh = sceDisplayGetVcount();
        const auto ticks = refresh - previousRefresh;
        if(menu&&menu13.page==experience13::Menu::Title){const unsigned step=std::min<unsigned>(ticks,4);const unsigned oldTitle=titleFrames14;titleFrames14=std::min(hud252::readyTicks,titleFrames14+step);if(oldTitle<hud252::moveTicks&&titleFrames14>=hud252::moveTicks)titleSound256();if(titleFrames14==hud252::readyTicks)titlePromptTicks211=(titlePromptTicks211+step)%60;if(titlePressed252){titlePress252+=step;if(titlePress252>=hud252::pressTicks){titlePressed252=false;menu13.go(experience13::Menu::Main);}}}
        if(menu&&menu13.pauseBackdrop())pauseAge203=std::min<unsigned>(60,pauseAge203+std::min<unsigned>(ticks,4));
        if(menu){menuTicks202=(menuTicks202+std::min<unsigned>(ticks,4))%48; if(menu13.page==experience13::Menu::Intro)introAge202=std::min<unsigned>(ui202::introTicks,introAge202+std::min<unsigned>(ticks,4));}
        constexpr unsigned shotChord233=PSP_CTRL_DOWN|PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER;
        constexpr unsigned shotButtons=shotChord233|PSP_CTRL_UP|PSP_CTRL_LEFT|PSP_CTRL_RIGHT|PSP_CTRL_SELECT|PSP_CTRL_START|PSP_CTRL_TRIANGLE|PSP_CTRL_CIRCLE|PSP_CTRL_CROSS|PSP_CTRL_SQUARE;
        const bool shot233=screenshotChord.update(pad.Buttons,shotChord233,shotButtons);
        const unsigned raw14=screenshotChord.filter(pad.Buttons,shotChord233);
        const unsigned rawPressed14=raw14&~previousRaw14;pad.Buttons=map14(raw14);
        #if JK_DEV_TOOLS
        if(centerUnlock.update(menu&&menu13.page==experience13::Menu::Credits&&!hardware16.active&&!ending232.active,
                bool(rawPressed14&PSP_CTRL_TRIANGLE),bool(rawPressed14&~PSP_CTRL_TRIANGLE),uint32_t(refresh))){
            music.setDiagnosticTelemetry(true);
            devcenter::open(centerContext());
            music.setDiagnosticTelemetry(false);
            invalidate233();texMode212=-1;diagnostics.resetWindow();fps252.reset();
            previousRefresh=sceDisplayGetVcount();SceCtrlData after{};sceCtrlPeekBufferPositive(&after,1);
            previousRaw14=after.Buttons;previousButtons=map14(after.Buttons);previousInput={};continue;
        }
        #endif
        #if JK_DEV_TOOLS
        constexpr unsigned benchChord212=PSP_CTRL_SELECT|PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER;
        if(JK_DEV_TOOLS&&!dev.enabled&&!menu&&!hardware16.active&&!trace10.active&&!noclip&&!showStats&&!talking &&
           (raw14&benchChord212)==benchChord212&&(previousRaw14&benchChord212)!=benchChord212){
            saver.flush(); // only pending normal gameplay saves, no benchmark positions saved
            runPerf212(*content,campaign,music,hasForeground,stats);
            previousRefresh=sceDisplayGetVcount();previousRaw14=raw14;previousButtons=pad.Buttons;previousInput={};
            jumpGate18.arm(false);diagnostics.resetWindow();continue;
        }
        #endif
        const bool l203b=raw14&PSP_CTRL_LTRIGGER, r203b=raw14&PSP_CTRL_RTRIGGER;
        const bool leftShortcut203b=l203b&&((pad.Buttons&PSP_CTRL_SQUARE)||(practice13.active&&(pad.Buttons&(PSP_CTRL_CIRCLE|PSP_CTRL_TRIANGLE|PSP_CTRL_SELECT))));
        const auto motion203b=ui202::shoulderMotion(bool(pad.Buttons&PSP_CTRL_LEFT),bool(pad.Buttons&PSP_CTRL_RIGHT),l203b,r203b,leftShortcut203b);
        platformer::Input input{motion203b.left,motion203b.right,bool(pad.Buttons & PSP_CTRL_CROSS)};
        if(!menu)input.jump=jumpGate18.filter(input.jump);
        const auto pressed = pad.Buttons & ~previousButtons;
        if(JK_DEV_TOOLS&&shoulderCapture203b.tick(l203b&&r203b&&!(gameSettings.dualJump&&!gameSettings.circleJump&&practice13.active&&(raw14&PSP_CTRL_CIRCLE)),std::min<unsigned>(ticks,4))){if(hardware16.active)hardware16.stop();else if(hardware16.pending&&hardware16.status<0)hardware16.status=0;else if(!menu&&!hardware16.pending){hardware16.begin(campaign,gameSettings.profile,practice13.active);hardware16.baseHits=diagnostics.cacheHits;hardware16.baseMisses=diagnostics.cacheMisses;hardware16.basePrefetch=diagnostics.prefetches;hardware16.baseSaveErrors=saver.failedWrites();}}
        constexpr unsigned hudChord203b=PSP_CTRL_SELECT|PSP_CTRL_RTRIGGER;
        if(JK_DEV_TOOLS&&menu&&menu13.pauseBackdrop()&&(raw14&hudChord203b)==hudChord203b&&(previousRaw14&hudChord203b)!=hudChord203b&&!l203b) {
            diagnostics.enabled = !diagnostics.enabled;
            diagnostics.resetWindow();
        }
        bool devConsumed=false;
#if JK_DEV_TOOLS
        const unsigned devChord=PSP_CTRL_LTRIGGER|PSP_CTRL_SELECT;
        const bool devToggle=dev.enabled&&!practice13.active&&!menu&&!ending232.active&&(raw14&devChord)==devChord&&(previousRaw14&devChord)!=devChord;
        if(devToggle){dev.open=!dev.open;if(dev.open){dev.target=dev255::screen(content->pack.world,player);dev.status="Ready";showStats=false;}else{jumpGate18.arm(false);input.jump=false;}devConsumed=true;}
        if(dev.enabled&&dev.open&&!menu&&!ending232.active&&!devConsumed){
            auto& w=content->pack.world;
            if(rawPressed14&PSP_CTRL_UP)dev.selected=dev255::wrap(dev.selected-1,dev255::count);
            if(rawPressed14&PSP_CTRL_DOWN)dev.selected=dev255::wrap(dev.selected+1,dev255::count);
            const int delta=(rawPressed14&PSP_CTRL_RIGHT)?1:(rawPressed14&PSP_CTRL_LEFT)?-1:0;
            if(delta){switch(dev.selected){case 0:dev.target=1+dev255::wrap(dev.target-1+delta,w.roomCount);break;case 2:dev.dropHeight=std::clamp(dev.dropHeight+delta*16,16,320);break;case 7:dev.npc=dev255::wrap(dev.npc+delta,int(dialogue20::npcCount));break;case 8:dev.progress=std::clamp(dev.progress+delta,1,43);break;case 9:dev.raven=dev255::wrap(dev.raven+delta,int(dialogue20::ravenCount)+1);break;default:break;}}
            if(rawPressed14&PSP_CTRL_CIRCLE){dev.open=false;jumpGate18.arm(false);input.jump=false;}
            else if(rawPressed14&(PSP_CTRL_CROSS|PSP_CTRL_SQUARE)){
                bool ok=true,moved=false;platformer::Player next=player;const char* status="Applied";
                switch(dev.selected){
                    case 0:ok=dev255::supported(w,dev.target,240,260,next);moved=ok;if(ok)dev.open=false;break;
                    case 1:if(noclip){ok=dev255::releaseFlight(w,next);if(ok){noclip=false;moved=true;}}else{noclip=true;conversation20={};talking=nullptr;dev.frozen=false;}dev.open=!ok;break;
                    case 2:ok=dev255::drop(w,next,dev.dropHeight);moved=ok;if(ok)dev.open=false;break;
                    case 3:dev.hitbox=!dev.hitbox;break;
                    case 4:dev.terrain=!dev.terrain;break;
                    case 5:dev.hud=!dev.hud;break;
                    case 6:if(noclip){ok=false;break;}dev.frozen=!dev.frozen;dev.open=false;break;
                    case 7:if(!npcData20){ok=false;break;}else{const auto& n=npcData20->npcs[dev.npc];ok=dev255::supported(w,n.screen,n.triggerX,n.triggerY,next,[&](int x,int y){return dialogue20::touches(n,n.screen,x,y,platformer::width253(w)/platformer::unit,platformer::height253(w)/platformer::unit);});moved=ok;if(ok)dev.open=false;}break;
                    case 8:stats.awards=(stats.awards&~dialogue20::progressMask)|(unsigned(dev.progress)<<16);conversation20={};break;
                    case 9:if(!npcData20){ok=false;break;}else{const auto& n=npcData20->perches[std::min(unsigned(dev.raven),dialogue20::ravenCount-1)];ok=dev255::supported(w,n.screen,n.x-9,n.y-26,next);if(ok){stats.awards=(stats.awards&~(dialogue20::ravenMask|dialogue20::goldRing|dialogue20::shoes))|(unsigned(dev.raven)<<26);moved=true;dev.open=false;}}break;
                    case 10:stats.awards=(stats.awards&~dialogue20::shoes)|dialogue20::goldRing;conversation20={};break;
                    case 11:stats.inventory|=1u;stats.awards=(stats.awards&~dialogue20::goldRing)|dialogue20::shoes|perf232::victoryFlag;gameSettings.disabledOutfits=0;settingsDirty=true;break;
                    case 12:stats.awards=0;stats.inventory=0;conversation20={};ravenFlight210.reset();location11={};break;
                    case 13:ok=dev255::supported(w,w.roomCount,345,260,next,[&](int x,int){return x>=327;});if(ok){moved=true;stats.awards&=~(perf232::victoryFlag|dialogue20::completed);ending232.begin(observedEndingReady259()&&outfit251::observedEndingCompatible(stats,gameSettings.disabledOutfits,availableEndingWear291()));victorySaveError240=false;if(endingMusic240)music.start(4,23);dev.open=false;}break;
                    case 14:dev.shot=true;dev.open=false;break;
                    case 15:dev.open=false;break;
                }
                if(moved){player=next;noclip=false;dev.frozen=false;conversation20={};ravenFlight210.reset();animation={};dust={};talking=nullptr;location11.dismiss();savePending=true;}
                if(!ok)status="Blocked: no valid position/resource";
                dev.status=status;devLog(dev255::labels[dev.selected],ok?"applied":"blocked",w,player,stats);jumpGate18.arm(false);input.jump=false;
            }
            devConsumed=true;
        }
        if(dev.enabled&&dev.frozen&&!dev.open&&!menu&&!ending232.active&&!devConsumed){
            if(rawPressed14&PSP_CTRL_RTRIGGER){platformer::Input one{bool(raw14&PSP_CTRL_LEFT),bool(raw14&PSP_CTRL_RIGHT),bool(raw14&PSP_CTRL_CROSS)};advance(one);devLog("single_step","applied",content->pack.world,player,stats);}devConsumed=true;
        }
#endif
        const bool dialoguePress = !devConsumed && !ending232.active && npcData20 && !menu && !noclip && !showStats &&
            (pressed & PSP_CTRL_SQUARE) && !(pad.Buttons & PSP_CTRL_LTRIGGER);
        if (dialoguePress) {
            const auto flags = stats.awards;
            conversation20.advance(*npcData20, gameSettings.spanish, stats.awards);
            savePending |= flags != stats.awards;
        }
        if(!menu&&player.grounded)airSave16=false;
        const bool wasMenu203=menu;
        uint32_t droppedBefore16=diagnostics.droppedTicks;
        if(devConsumed){previousInput={};}
        else if(ending232.active){
            ending232.tick(std::min<unsigned>(ticks,4));for(unsigned i=0;i<std::min<unsigned>(ticks,4);++i)animation.advance(player,content->pack,player.x,false,false);
            if(ending232.summary()&&((!polish256::completed(stats)&&!victorySaveError240)||(rawPressed14&(PSP_CTRL_START|PSP_CTRL_CROSS|PSP_CTRL_SQUARE)))){
                const bool requestedExit=(rawPressed14&(PSP_CTRL_START|PSP_CTRL_CROSS|PSP_CTRL_SQUARE))!=0;
                content240::complete(stats);
                const bool requested=saveRun();saver.flush();bool first=requested&&!saver.error&&content240::verifiedVictory(runStore,stats);
                bool second=false;if(first){const bool again=saveRun();saver.flush();second=again&&!saver.error&&content240::verifiedVictory(runStore,stats);}
                savePending=false;victorySaveError240=!first||!second;
                {int f=open("jk-diag250-victory-play.txt",O_WRONLY|O_CREAT|O_APPEND,0666);if(f>=0){Hardware16::writeFormat(f,"victory_save,%s\n",victorySaveError240?"failed":"verified");close(f);}}
                if(requestedExit&&!victorySaveError240){saver.reset(false);saved10=false;classicStarted14=false;checkpoints.reset();player=spawn;lastRest={player.x/platformer::unit,player.y/platformer::unit};savedRoom=platformer::roomOf(player);location11={};animation={};dust={};conversation20={};ravenFlight210.reset();ending232={};menu=true;menu13.go(experience13::Menu::Main);if(access("data/menu13.music.jka",R_OK)==0||access("data/menu13.music.pcm",R_OK)==0)music.menu();else music.stop();{int f=open("jk-diag250-victory-play.txt",O_WRONLY|O_CREAT|O_APPEND,0666);if(f>=0){Hardware16::writeFormat(f,"victory_menu,entered\n");close(f);}}}
            }
        } else if (menu) {
            using M=experience13::Menu;
            const auto menuPressed=menu13.page==M::Pause&&pauseAge203<ui202::pauseContentAt?0u:rawPressed14;
            const bool back14=menuPressed&PSP_CTRL_CIRCLE;
            const bool accept=menuPressed&(PSP_CTRL_START|PSP_CTRL_CROSS|PSP_CTRL_SQUARE);
            if (menuPressed & PSP_CTRL_UP) menu13.move(-1);
            if (menuPressed & PSP_CTRL_DOWN) menu13.move(1);
            auto enter13=[&](){if(!practice13.active){if(saveBlocked14)return;classicStarted14=true;}jumpGate18.arm(player.charge>0);if(jumpGate18.blocked)input.jump=false;menu=false;showStats=false;talking=nullptr;updateMusic(true);};
            auto main13=[&](){if(practice13.active){practice13.leave(player,stats);conversation20={};ravenFlight210.reset();lastRest=classicRest13;noclip=false;replay13.stop();replay13.count=0;animation={};dust={};}else {const bool requested=saveRun();saver.flush();if(requested&&saver.error){switchError15=true;return;}}saver.flush();menu13.go(M::Main);if(access("data/menu13.music.pcm",R_OK)==0||access("data/menu13.music.jka",R_OK)==0)music.menu();else music.stop();};
            auto intro202=[&](){if(content->pack.world.roomCount==43&&controls11::originalSprites(content->pack)){introAge202=0;menu13.go(M::Intro);if(access("data/opening274.pcm",R_OK)==0)music.opening();else music.stop();}else enter13();};
            const auto adjustOption = [&](int direction) {
                settingsDirty |= adjustGameOption(direction, music, stableClockFrames);
            };
            auto back202=[&](){
                if(menu13.page==M::Options)persistSettings();
                switch(menu_navigation::back(menu13)){
                case menu_navigation::BackAction::Resume:enter13();break;
                case menu_navigation::BackAction::Title:titleFrames14=titlePromptTicks211=titlePress252=0;titlePressed252=false;menu13.go(M::Title);break;
                default:break;
                }
            };
            if(menuPressed&(PSP_CTRL_LEFT|PSP_CTRL_RIGHT)){adjustOption(menuPressed&PSP_CTRL_LEFT?-1:1);}
            if(menu13.page==M::Intro){
                if(introAge202>=ui202::introTicks)enter13();
                else if(accept)introAge202=ui202::skipIntro(introAge202);
            }
            else if(back14)back202();
            else if(menu13.pauseBackdrop() && (menuPressed&PSP_CTRL_START)){persistSettings();enter13();}
            else if(accept){switch(menu13.page){
                case M::Title:if((menuPressed&PSP_CTRL_START)&&!titlePressed252){if(titleFrames14<hud252::moveTicks)titleSound256();titleFrames14=hud252::readyTicks;titlePress252=0;titlePressed252=true;}break;
                case M::Main:switch(menu13.selected){
                    case 0:switch(polish256::mainAction(classicStarted14,stats,saveBlocked14)){case polish256::MainAction::Blocked:break;case polish256::MainAction::Resume:restoreLocation();enter13();break;case polish256::MainAction::StartNew:player=spawn;stats={};location11={};conversation20={};ravenFlight210.reset();animation={};dust={};classicStarted14=true;intro202();break;}break;
                    case 1:if(classicStarted14&&!player.grounded)airSave16=true;else if(!saveBlocked14){if(!classicStarted14){player=spawn;stats={};location11={};classicStarted14=true;intro202();}else{menu13.confirmBack=M::Main;menu13.go(M::Confirm);}}break;
                    case 2:menu13.extrasBack=M::Main;menu13.go(M::Extras);break;
                    case 3:menu13.back=M::Main;menu13.go(M::Options);break;
                    case 4:menu13.quitConfirm278=true;menu13.confirmBack=M::Main;menu13.go(M::Confirm);break;
                }break;
                case M::Confirm:if(menu13.quitConfirm278){if(menu13.selected==1)exitRequested=true;else back202();break;}if(menu13.selected==1&&!saveBlocked14){
                    if(practice13.active){main13();break;}
                    if(menu13.confirmBack==M::Pause){
                        saver.flush();if(!giveup250::abandon(runStore,campaign,gameSettings.profile)){switchError15=true;break;}
                        saver.reset(false);runStore.seq=0;runStore.slot=-1;runStore.damaged=0;runStore.recovered=false;checkpoints.reset();
                        classicStarted14=false;saved10=false;savePending=false;saveRecovered14=false;airSave16=false;
                        player=spawn;stats={};lastRest={player.x/platformer::unit,player.y/platformer::unit};savedRoom=platformer::roomOf(player);
                        conversation20={};ravenFlight210.reset();animation={};dust={};location11={};noclip=false;showStats=false;talking=nullptr;replay13.stop();replay13.count=0;
                        main13();break;
                    }
                    classicStarted14=true;player=spawn;stats={};conversation20={};ravenFlight210.reset();lastRest={player.x/platformer::unit,player.y/platformer::unit};animation={};dust={};location11={};savedRoom=platformer::roomOf(player);savePending=false;airSave16=false;saveRun();intro202();
                }else back202();break;
                case M::Pause:switch(menu13.selected){
                    case 0:enter13();break;
                    case 1:menu13.back=M::Pause;menu13.go(M::Options);break;
                    case 2:menu13.extrasBack=M::Pause;menu13.go(M::Extras);break;
                    case 3:if(!player.grounded){airSave16=true;break;}main13();break;
                    case 4:menu13.confirmBack=M::Pause;menu13.go(M::Confirm);break;
                }break;
                case M::Slots:menu13.go(M::Main);break;
                case M::Options:switch(menu13.selected){case 0:menu13.go(M::Graphics);break;case 1:menu13.go(M::Controls);break;case 2:menu13.go(M::Audio);break;case 3:menu13.go(M::InGame);break;default:back202();break;}break;
                case M::Graphics:case M::Audio:case M::InGame:if(menu13.optionIndex()>=0)adjustOption(1);else back202();break;
                case M::Controls:if(menu13.selected<3)adjustOption(1);else if(menu13.selected==3){gameSettings.resetControls();settingsDirty=true;}else back202();break;
                case M::Extras:switch(menu13.selected){case 0:menu13.go(M::Inventory);break;case 1:menu13.creditsPage=0;menu13.go(M::Credits);break;case 2:menu13.go(M::Attribution);break;case 3:menu13.go(M::Summary);break;default:back202();break;}break;
                case M::Credits:if(menu13.creditsPage<int(ui202::creditPages)-1)++menu13.creditsPage;else back202();break;
                case M::Inventory:if(menu13.selected==4)back202();else if(outfit251::toggle(stats,gameSettings.disabledOutfits,unsigned(menu13.selected))){settingsDirty=true;persistSettings();}break;
                case M::Summary:case M::Attribution:back202();break;
                case M::Intro:break;
            }}
            if(failed)break;
        } else if (JK_DEV_TOOLS && (pressed & PSP_CTRL_SQUARE) && (pad.Buttons & PSP_CTRL_LTRIGGER)) {
            if(trace10.active)trace10.finish();else if(!noclip)trace10.begin();
        } else if (practice13.active && (pressed & PSP_CTRL_CIRCLE)) {
            if(replay13.recording||replay13.playing){replay13.stop();}else if(!noclip && (pad.Buttons&PSP_CTRL_LTRIGGER)){replay13.play(player,stats);conversation20={};ravenFlight210.reset();animation={};dust={};}else if(!noclip){replay13.begin(player,stats);}
        } else if (JK_DEV_TOOLS && practice13.active && (pressed & PSP_CTRL_TRIANGLE) && (pad.Buttons & PSP_CTRL_LTRIGGER)) {
            replay13.stop();
            if(noclip){flightBlocked17=!polish17::endFlight(player,content->pack.world);if(!flightBlocked17){noclip=false;jumpGate18.arm(false);input.jump=false;animation={};dust={};location11.dismiss();}}
            else {noclip=true;flightBlocked17=false;talking=nullptr;conversation20={};ravenFlight210.reset();showStats=false;}
        } else if (noclip) {
            if (pressed & PSP_CTRL_START) {menu=true; menu13.go(experience13::Menu::Pause); music.stop();}
            else {if(pressed&(PSP_CTRL_UP|PSP_CTRL_DOWN|PSP_CTRL_LEFT|PSP_CTRL_RIGHT))flightBlocked17=false;session09::fly(player,content->pack.world,int(input.right)-int(input.left),int(bool(pad.Buttons&PSP_CTRL_DOWN))-int(bool(pad.Buttons&PSP_CTRL_UP)),bool(pad.Buttons&PSP_CTRL_CROSS),bool(pressed&PSP_CTRL_TRIANGLE));}
        } else if (pressed & PSP_CTRL_TRIANGLE) {
            showStats=!showStats; player.charge=0;if(!showStats)jumpGate18.arm(false);
        } else if (showStats) {
            player.charge=0;
            if(pressed & PSP_CTRL_START){showStats=false;menu=true;menu13.go(experience13::Menu::Pause);music.stop();saveRun();}
        } else if (talking) {
            if(pressed&PSP_CTRL_START){talking=nullptr;menu=true;menu13.go(experience13::Menu::Pause);music.stop();saveRun();}
            else if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_SQUARE)) {talking=nullptr;jumpGate18.arm(false);input.jump=false;}
        } else if ((pressed & PSP_CTRL_SQUARE) && !npcData20 && (talking = nearbyNpc(content->pack, player))) {
            player.charge = 0;
        } else if (pressed & PSP_CTRL_START) {
            menu = true; menu13.go(experience13::Menu::Pause);
            music.stop();
            saveRun();
        } else if (pressed & PSP_CTRL_SELECT) {
            if(practice13.active){replay13.stop();if(pad.Buttons&PSP_CTRL_LTRIGGER)practice13.setMark(player,stats);else{practice13.restore(player,stats);conversation20={};ravenFlight210.reset();animation={};dust={};}}else if(player.grounded)saveRun();
        } else if (powerTransition) {
            player.charge = 0;
        } else if (ticks > 0) {
            // Missed refreshes use the last known input; this tick uses the new sample.
            const unsigned int steps=std::min<unsigned int>(ticks,maxCatchup);
            diagnostics.droppedTicks += ticks-steps;
            for (unsigned int tick = 1; tick < steps; ++tick)
                advance(previousInput);
            advance(input);
        }
        if(!wasMenu203&&menu&&menu13.page==experience13::Menu::Pause){pauseAge203=0;}
        const bool refreshTextures = powerTransition;
        if (!menu && !(ending232.active&&endingMusic240) && !(events13&(PSP_POWER_CB_SUSPENDING|PSP_POWER_CB_STANDBY))) updateMusic(powerTransition);
        powerTransition = false;
        previousRefresh = refresh;
        previousInput = (menu||devConsumed)?platformer::Input{}:input;
        previousButtons = pad.Buttons;previousRaw14=raw14;

        const auto pose = scenePose(player);
        const int room = pose.room;
        bool loaded=false; const uint16_t* page=nullptr;const uint16_t* front=nullptr;
        const auto loadStart = (diagnostics.enabled||hardware16.active) ? sceKernelGetSystemTimeWide() : 0;
        const auto missesBefore17=content->rooms.misses();
        const bool pauseBackdrop17=menu13.pauseBackdrop()||(menu&&menu13.page==experience13::Menu::Intro&&introAge202>=ui202::introTextEnd);
        if((!menu || pauseBackdrop17) && !content->rooms.acquire(content->pack,room,page,front,loaded)){
            if(powerEvents13.load()){previousRefresh=sceDisplayGetVcount();continue;}
            if(!reopenCampaign() || !content->rooms.acquire(content->pack,room,page,front,loaded)){
                resumeLog("demand_read_failed", -1);failed=true;break;
            }
            previousRefresh=sceDisplayGetVcount();fps252.reset();music.reopen();
            resumeLog("demand_read_recovered", 0);
        }
        const bool demandMiss17=content->rooms.misses()!=missesBefore17;
        uint32_t load16=0;
        if ((diagnostics.enabled||hardware16.active) && demandMiss17) {load16=uint32_t(sceKernelGetSystemTimeWide()-loadStart);diagnostics.roomLoad=load16;}
        const int screen19=43-room;
        const int predictedDirection=render_policy::streamDirection(player.vy,player.y-room*platformer::roomHeight*platformer::unit,platformer::roomHeight*platformer::unit);
        if(campaign==4&&content->pack.world.roomCount==43&&(!menu||pauseBackdrop17)){
            const auto scrollStart=hardware16.active?sceKernelGetSystemTimeWide():0;
            const bool stall=scroll19.acquire(screen19);
            if(hardware16.active&&!menu&&parallax19::eligible(screen19)){
                hardware16.scrollSlots=unsigned(scroll19.capacity());
                if(scroll19.header())++hardware16.scrollFrames;else ++hardware16.scrollFallbackFrames;
                if(stall){++hardware16.scrollStalls;hardware16.scrollLoadMax=std::max<uint32_t>(hardware16.scrollLoadMax,uint32_t(sceKernelGetSystemTimeWide()-scrollStart));}
                if(gameSettings.parallax)++hardware16.scrollMotionFrames;
            }
            if(!menu&&!ending232.active){
                const int direction=hybridRequested?predictedDirection:player.vy>0?-1:player.vy<0?1:player.y-room*platformer::roomHeight*platformer::unit>180*platformer::unit?-1:1;
                scroll19.predict(screen19,direction);
            }
        }
        bool rendererChanged=false;
        if(hybridRequested){
            const bool compatible=campaign==4&&content->pack.world.roomCount==43&&
                controls11::originalSprites(content->pack)&&play254&&vram212.available();
            const bool gameplay=page&&!menu&&!ending232.active;
            const unsigned wanted=hybridPolicy.select(screen19,compatible,gameplay,refreshTextures);
            if(wanted!=perfMode212){
                perfMode212=wanted;
                invalidate233();
                empty230={};
                cull232={};
                rendererChanged=true;
            }
            // Eligible parallax rooms require their validated CLUT sidecar.
            if(wanted&&parallax19::eligible(screen19)&&
                (!scroll19.header()||!prepareClut233(screen19,refreshTextures))){
                hybridPolicy.reject();
                perfMode212=0;
                invalidate233();
                empty230={};
                cull232={};
                rendererChanged=true;
                ++hybridFallbacks;
            }
            if(gameplay)++hybridFrames[perfMode212==447?1:perfMode212==511?2:0];
        }else{
            if(page&&campaign==4&&content->pack.world.roomCount==43)prepareClut233(screen19,refreshTextures);
            else if(clutKey233.screen!=-1)invalidate233();
        }
        if(!menu&&!ending232.active){
            if(hybridRequested)clutRoom231.predict(screen19,predictedDirection);
            if(integratedRequested)content->rooms.predictDirection(content->pack,room,-predictedDirection,true);
            else content->rooms.predict(content->pack,room,player.vy,player.y-room*platformer::roomHeight*platformer::unit);
        }
        diagnostics.cacheHits=content->rooms.hits();diagnostics.cacheMisses=content->rooms.misses();diagnostics.prefetches=content->rooms.prefetches();
#if JK_DEV_TOOLS
        if(dev.enabled)devPlayer=player;
#endif
        const auto measured = draw(pose, content->pack, page, front, animation, dust, talking,
                                   menu, campaignError, loaded || refreshTextures || rendererChanged,
                                   diagnostics, hasForeground, music, stats, noclip, showStats);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
        if(gameSettings.fps&&!menu&&!events13&&!shot233)fps252.present(sceKernelGetSystemTimeWide());else fps252.reset();
#if JK_DEV_TOOLS
        if(dev.enabled&&dev.shot){dev.shot=false;sceDisplayWaitVblankStart();char path[96];std::snprintf(path,sizeof(path),"jk-shot250-dev-S%02d-%llu.rgb565",screen19,static_cast<unsigned long long>(sceKernelGetSystemTimeWide()));devLog("capture",capture233(path)?"saved":"failed",content->pack.world,player,stats);}
#endif
        if(shot233){
            sceDisplayWaitVblankStart();
            const auto stamp=static_cast<unsigned long long>(sceKernelGetSystemTimeWide());
            char path[120];bool saved=false;
            // Keep legacy raw gallery capture compatibility, but expose PNG in every build.
            if(launch.galleryCapture){
                std::snprintf(path,sizeof(path),"jk-shot250-S%02d-M%u-%llu.rgb565",screen19,perfMode212,stamp);
                capture233(path);
            }
            if(mkdir("screenshots",0777)==0||errno==EEXIST){
                for(unsigned i=0;i<100;++i){
                    std::snprintf(path,sizeof(path),"screenshots/JumpKinglet-S%02d-%llu-%02u.png",screen19,stamp,i);
                    if(access(path,F_OK)==0)continue;
                    saved=psp_capture::writePng(list,path);break;
                }
            }
            if(!saved){
                if(FILE* log=std::fopen("jk-screenshot-error.txt","a")){
                    std::fprintf(log,"capture failed on screen %d\n",screen19);std::fclose(log);
                }
            }
            // Exclude storage latency from the optional diagnostic FPS window.
            // Normal simulation and timer retain their existing tick policy.
            diagnostics.resetWindow();
            if(hardware16.active)hardware16.gap();
        }
        if(hardware16.active&&(hardware16.campaign!=campaign||hardware16.profile!=gameSettings.profile||hardware16.practice!=practice13.active))hardware16.stop();
        if(hardware16.active){if(menu||talking||refreshTextures)hardware16.gap();else{auto now16=sceKernelGetSystemTimeWide();hardware16.sample(now16,sceDisplayGetVcount(),measured.cpu,measured.ge,uint32_t(now16-measured.geEnd),measured.commandBytes,unsigned(room),load16,demandMiss17,diagnostics.droppedTicks-droppedBefore16);}
            hardware16.cacheHits=diagnostics.cacheHits-hardware16.baseHits;hardware16.cacheMisses=diagnostics.cacheMisses-hardware16.baseMisses;hardware16.prefetches=diagnostics.prefetches-hardware16.basePrefetch;hardware16.saveErrors=saver.failedWrites()-hardware16.baseSaveErrors;
            if(batteryPollFrames==0)hardware16.power(batteryPercent,scePowerGetBatteryTemp(),scePowerGetBatteryVolt(),scePowerIsPowerOnline(),sceKernelTotalFreeMemSize()/1024,sceKernelMaxFreeMemSize()/1024,unsigned(std::max(0,scePowerGetCpuClockFrequencyInt())));}
        if(hardware16.pending&&menu&&hardware16.status==0)hardware16.exportFile("jk-hardware19.csv");
        if (diagnostics.enabled && (refreshTextures || menu || talking))
            diagnostics.resetWindow();
        if (diagnostics.enabled && !menu && !talking) {
            const auto now = sceKernelGetSystemTimeWide();
            if (diagnostics.frame(now, sceDisplayGetVcount(), measured.cpu, measured.ge,
                                  now - measured.geEnd, measured.commandBytes)) {
                diagnostics.freeKiB = sceKernelTotalFreeMemSize() / 1024;
                diagnostics.largestKiB = sceKernelMaxFreeMemSize() / 1024;
                diagnostics.cpuMHz=unsigned(std::max(0,scePowerGetCpuClockFrequencyInt()));
            }
        }
        if (savePending && !noclip) {
            saveRun(); savedRoom=platformer::roomOf(player); savePending=false;
        }
        saver.pump();saved10=classicStarted14&&saver.saved&&!polish256::completed(stats);saveError10=saver.error;
        // Explicit opt-in: 166 MHz after stable refreshes; revert immediately on a missed refresh.
        if(!menu13.eco){stableClockFrames=0;if(clock13!=originalClock13 && originalClock13>0 && scePowerSetCpuClockFrequency(originalClock13)>=0)clock13=originalClock13;}
        else if(originalClock13>=166){if(ticks>1||loaded||events13){stableClockFrames=0;if(clock13!=originalClock13&&scePowerSetCpuClockFrequency(originalClock13)>=0)clock13=originalClock13;}else if(stableClockFrames<600&&++stableClockFrames==600&&clock13!=166&&scePowerSetCpuClockFrequency(166)>=0)clock13=166;}


    }

    if (!failed) {
        noclip=false;
        if(practice13.active){practice13.leave(player,stats);conversation20={};ravenFlight210.reset();lastRest=classicRest13;}
        saveRun();
    }
    if (checkpoints && !failed && !saveBlocked14 && classicStarted14 && gameSettings.profile==0) {
        const checkpoint::Position rest{player.x / platformer::unit, player.y / platformer::unit};
        if (player.grounded && platformer::validSpawn(content->pack.world, rest.x, rest.y))
            lastRest = rest;
        checkpoints->save(lastRest);
    }
    if(JK_DEV_TOOLS&&hybridRequested){
        if(FILE* f=std::fopen("jk-diag-hybrid-play.csv","w")){
            std::fprintf(f,"mode0_frames,mode447_frames,mode511_frames,clut_fallbacks,status\n%u,%u,%u,%u,%s\n",
                hybridFrames[0],hybridFrames[1],hybridFrames[2],hybridFallbacks,
                failed?"runtime_failure":"loop_completed");
            std::fclose(f);
        }
    }
    mark222("save_worker_shutdown","begin");persistSettings();saver.shutdown();mark222("save_worker_shutdown","returned");
    if(hardware16.active)hardware16.stop();
    if(hardware16.pending)hardware16.exportFile("jk-hardware19.csv");
    if(clock13!=originalClock13&&originalClock13>0)scePowerSetCpuClockFrequency(originalClock13);
    if(trace10.active)trace10.finish();
    mark222("music_shutdown","begin");music.shutdown();mark222("music_shutdown","returned");
    mark222("parallax_shutdown","begin");invalidate233();clutRoom231.closeRoom();scroll19.shutdown();mark222("parallax_shutdown","returned");
    mark222("rooms_shutdown","begin");if(content)content->rooms.shutdown();mark222("rooms_shutdown","returned");
    mark222("sfx_release","begin");if(sfxChannel10>=0)sceAudioChRelease(sfxChannel10);
    if(sfxChannelAlt10>=0)sceAudioChRelease(sfxChannelAlt10);
    if(titleChannel256>=0)sceAudioChRelease(titleChannel256);
    for(int ch:speechChannels275)if(ch>=0)sceAudioChRelease(ch);
    mark222("sfx_release","returned");
    if(diag222&&guStarted){progress222("REPORTS READY - RETURNING TO XMB",99);sceKernelDelayThread(1200000);}
    mark222("gu_term","begin");if (guStarted) sceGuTerm();mark222("gu_term","returned");
    mark222("free_sidecars","begin");if (dialogueBlock20 >= 0) sceKernelFreePartitionMemory(dialogueBlock20);
    if (weatherBlock20 >= 0) sceKernelFreePartitionMemory(weatherBlock20);
    if (fontsBlock201 >= 0) sceKernelFreePartitionMemory(fontsBlock201);
    if(liveActorBlock259>=0)sceKernelFreePartitionMemory(liveActorBlock259);
    if(liveSkyBlock259>=0)sceKernelFreePartitionMemory(liveSkyBlock259);
    if(liveWearBlock291>=0)sceKernelFreePartitionMemory(liveWearBlock291);
    mark222("free_sidecars","returned");mark222("audio_release","begin");const bool audioReleased = audioChannel < 0 || sceAudioChRelease(audioChannel) >= 0;mark222("audio_release","returned");
    mark222("free_pack","begin");
    if (packFile >= 0)
        close(packFile);
    if (block >= 0 && audioReleased)
        sceKernelFreePartitionMemory(block);
    mark222("free_pack","returned");if (failed) showPackError();
    if (powerSlot >= 0)
        scePowerUnregisterCallback(powerSlot);
    if(autoDiagnostic221){FILE* done=std::fopen("jk-diag254-done.txt","w");if(done){std::fprintf(done,"diagnostic exit; inspect suite status\n");std::fclose(done);}}
    mark222("exit_game","calling");sceKernelExitGame();mark222("exit_game","returned");
    return 0;
}
