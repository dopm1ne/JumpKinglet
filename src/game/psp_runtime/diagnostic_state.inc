// Private implementation fragment. Included once inside psp_main.cpp's anonymous namespace.
// Keep include order; shared state has translation-unit lifetime.
// Diagnostic controls and lifecycle reporting.

static unsigned perfMode212=0; // opt-in until physical A/B evidence
static bool perfBench212=false;
static unsigned perfPercent212=0,perfScreen212=0;
static int perfBenchStatus212=0;
static uint64_t perfStart221=0;
static bool diag222=false;
static bool focus253=false;
static bool endingTiming260=false;
#if JK_DEV_TOOLS
static bool compareAll261=false;
static bool matrix262=false;
static bool candidate263=false,repair263=false,hardware264=false,physical280=false;
static constexpr unsigned physicalModes280[]={0,63,511};
static bool release281=false;
static constexpr unsigned hardwareModes264[]={0,1,0};
static constexpr unsigned candidates263[]={0,1,3,7};
static constexpr unsigned repairs263[]={0,32,63,511};
#endif
static bool creditBatch262=true;
static bool blackSkip266=true;
static unsigned motion268=JK_DEV_TOOLS?0u:3u;
#if JK_DEV_TOOLS
static constexpr unsigned modes262[]={0,1,3,7,31,63,95,159,287,511};
static bool stressScreen262(int screen){for(int n:{1,12,15,17,25,34,43})if(n==screen)return true;return false;}
static bool compare259=false; // independent renderer baseline in the short diagnostic suite
#endif
static bool play254=false;
#if JK_DEV_TOOLS
static dev255::Panel dev;
static platformer::Player devPlayer;
static void devLog(const char* action,const char* result,const platformer::World& w,const platformer::Player& p,const session09::Stats& st){
    const bool fresh=access("jk-dev255-events.csv",F_OK)!=0;FILE* f=std::fopen("jk-dev255-events.csv","a");if(!f)return;
    if(fresh)std::fprintf(f,"tick,action,result,screen,x_q8,y_q8,vx_q8,vy_q8,charge,recovery,grounded,awards,inventory\n");
    std::fprintf(f,"%u,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u\n",unsigned(st.ticks),action,result,dev255::screen(w,p),p.x,p.y,p.vx,p.vy,p.charge,p.recovery,int(p.grounded),unsigned(st.awards),unsigned(st.inventory));std::fclose(f);
}
#endif
static platformer::Terrain12 referenceTerrain253;
static bool referenceTerrainReady253=false;
#if JK_DEV_TOOLS
static bool selected253(int screen){for(int n:{1,6,25,26,31,35,43})if(n==screen)return true;return false;}
#endif
static psp_viewport::ScenePose scenePose(const platformer::Player& player) {
    return {player, focus253 || play254};
}

static uint64_t diagStart222=0;
static void mark222(const char* phase,const char* state){
    if(!diag222)return;
    int f=open("jk-diag250-lifecycle.csv",O_WRONLY|O_CREAT|O_APPEND,0666);
    if(f>=0){Hardware16::writeFormat(f,"%llu,%s,%s\n",static_cast<unsigned long long>((sceKernelGetSystemTimeWide()-diagStart222)/1000),phase,state);close(f);}
}
