template<class TitleSound, class SpeechSound>
static void runDiagnosticSuites(RuntimeAssets* content, int campaign,
                                const std::array<unsigned char,64>& zones,
                                CampaignMusic& music, bool hasForeground,
                                const session09::Stats& stats,
                                int sfxChannel10, TitleSound& titleSound256,
                                unsigned speechSamples275,
                                const int (&speechChannels275)[2],
                                SpeechSound& speak275){
#if !JK_DEV_TOOLS
    // Speech audit is compiled only in developer builds. The callbacks still
    // belong to main's audio session, so both builds share one interface.
    (void)speechSamples275;
    (void)speechChannels275;
    (void)speak275;
#endif
        FILE* audit256=access("data/delta-audit275.txt",R_OK)==0?nullptr:reportIo.open("jk-diag256-resources.csv","w");if(audit256){const int rc=titleSound256();reportIo.print(audit256,"resource,status\ntitle_hit_loaded,%u\ntitle_hit_audio_api,%d\nflight_base,%u\nflight_cap,%u\nflight_crown,%u\nflight_shoes,%u\n",unsigned(titleHitReady256),rc,unsigned(flyReady256[0]),unsigned(flyReady256[1]),unsigned(flyReady256[2]),unsigned(flyReady256[3]));reportIo.close(audit256);}
        if(campaign==4&&content->pack.world.roomCount==43&&profile11&&content->pack.world.terrain12){
            music.stop();
            #if JK_DEV_TOOLS
            if(access("data/fall-visual-audit.txt",R_OK)==0){
                motion268=3;
                if(FILE* seam=reportIo.open("jk-diag-scene-owner.csv","w")){
                    reportIo.print(seam,"case,arm,trial,frame,physics_screen,scene_screen,anchor_screen\n");reportIo.close(seam);
                }
                runTimerVisualAudit(*content,music);
                if(!cancel253())runFallVisualAudit(*content,campaign,zones,music);
                if(!cancel253())runObjectDepthAudit(*content,music);
            }
            else if(access("data/quick-audit94.txt",R_OK)==0||access("data/streaming-audit94.txt",R_OK)==0){
                using transition_audit::Scope;
                const bool quick=access("data/quick-audit94.txt",R_OK)==0;
                const bool streaming=access("data/streaming-audit94.txt",R_OK)==0;
                const auto scope=quick?Scope::Quick:Scope::Streaming;
                motion268=3;
                const bool verified=verifyDma284();
                music.start(campaign,zones[0]);
                const bool buffered=music.buffered();
                const int battery=scePowerGetBatteryLifePercent();
                const bool safe=!cancel253()&&(battery<0||battery>15)&&scePowerGetBatteryTemp()<45;
                dmaUpload284=verified;
                bool complete=false;
                if(quick!=streaming&&verified&&buffered&&safe)
                    complete=runPhysicalTransitions282(*content,campaign,zones,music,true,false,true,scope);
                dmaUpload284=false;
                if(FILE* f=reportIo.open("jk-diag940-scope.csv","w")){
                    reportIo.print(f,"scope,expected_frames,dma_verified,buffered_audio,completed,io_errors,status\n%s,%u,%u,%u,%u,%u,%s\n",
                        quick?"QuickAudit":"StreamingAudit",transition_audit::totalFrames(scope),unsigned(verified),unsigned(buffered),
                        unsigned(complete),reportIo.errors(),complete?"completed_review_required":"incomplete_or_blocked");
                    reportIo.close(f);
                }
                music.stop();
                mark222("focused94",complete?"returned_review_required":"incomplete_or_blocked");
            }
            else if(access("data/integrated-audit287.txt",R_OK)==0){
                motion268=3;
                const bool verified=verifyDma284();
                // Ensure the audio threads start even if the optional menu track is absent.
                music.start(campaign,zones[0]);
                const bool buffered=music.buffered();
                if(FILE* f=reportIo.open("jk-diag287-config.csv","w")){
                    reportIo.print(f,"dma_verified,buffered_audio,cpu_mhz,ending_ready,status\n%u,%u,%d,%u,%s\n",unsigned(verified),unsigned(buffered),int(scePowerGetCpuClockFrequencyInt()),unsigned(observedEndingReady259()),verified&&buffered?"candidate":"blocked");reportIo.close(f);
                }
                bool proceed=!cancel253();
                auto canRun=[&](){
                    const int battery=scePowerGetBatteryLifePercent();
                    proceed=proceed&&!cancel253()&&(battery<0||battery>15)&&scePowerGetBatteryTemp()<45;
                    return proceed;
                };
                dmaUpload284=verified;
                // Keep evidence even if a candidate component fails; the config
                // report makes fallback explicit and cannot be a passing gate.
                const bool recoveryOnly=access("data/integrated-audit-recovery.txt",R_OK)==0;
                if(access("data/full-visual-audit.txt",R_OK)==0&&!recoveryOnly&&canRun()){
                    runTimerVisualAudit(*content,music);
                    mark222("full_visual_falls","begin");runFallVisualAudit(*content,campaign,zones,music);mark222("full_visual_falls","returned");
                    if(canRun()){mark222("full_visual_layers","begin");runLayerSecretAudit(*content,music);mark222("full_visual_layers","returned");}
                    if(canRun()){mark222("full_visual_chimney","begin");runChimneyAudit(*content,music);mark222("full_visual_chimney","returned");}
                }
                if(recoveryOnly)mark222("integrated287","recovery_only");
                if(!recoveryOnly&&canRun()){mark222("integrated287_ascending","begin");runPhysicalTransitions282(*content,campaign,zones,music,true,false,true);mark222("integrated287_ascending","returned");}
                if(!recoveryOnly&&canRun()){
                    focus253=true;compare259=true;compareAll261=true;release281=true;
                    mark222("integrated287_visual","begin");runPerf212(*content,campaign,music,hasForeground,stats);
                    mark222("integrated287_visual",perfBenchStatus212==1?"processed":"incomplete");
                    release281=false;compare259=false;compareAll261=false;focus253=false;
                }
                if(canRun()){mark222("integrated287_physics","begin");const bool replay=runFocused253(*content,campaign,music,hasForeground,stats,false);mark222("integrated287_reference",replay?"processed":"incomplete");runAudit256(*content);runStress266(*content,music);mark222("integrated287_physics","returned");}
                if(canRun()){mark222("integrated287_audio","begin");runAudio266(campaign,zones,music);
                    if(FILE* f=reportIo.open("jk-diag275-speech.csv","w")){
                        const int accepted=speechSamples275?speak275():-1;
                        reportIo.print(f,"samples,channels,api_result,status\n%u,%u,%d,%s\n",speechSamples275,unsigned(speechChannels275[0]>=0)+unsigned(speechChannels275[1]>=0),accepted,accepted>=0?"accepted":speechSamples275?"blocked_audio":"blocked_missing_cue");reportIo.close(f);
                    }mark222("integrated287_audio","returned");}
                if(canRun()){mark222("integrated287_content","begin");runContent258();runInventoryPersistence259(*content);runRing276(*content,music);runNpcTriggerAudit(*content,music);mark222("integrated287_content","returned");}
                if(canRun()){mark222("integrated287_ui","begin");runMenu277(*content,music);runPresentation272(*content,music);mark222("integrated287_ui","returned");}
                if(canRun()){mark222("integrated287_ending","begin");runEndingIntegration259(*content,music);runEndingResidencyAB288(*content,music);runEndingRun260(*content,music);runOutfits281(*content,music);if(canRun())runEndingResidencyAB288(*content,music,true);if(canRun())runEndingRun260(*content,music,true);mark222("integrated287_ending","returned");}
                dmaUpload284=false;
                char ioStatus[48];
                std::snprintf(ioStatus,sizeof(ioStatus),"errors_%u",reportIo.errors());
                mark222("diagnostic_io",ioStatus);
                mark222("integrated287",canRun()?"returned_review_gates":"cancelled_or_power_limit");
            }
            else if(access("data/smooth-audit286.txt",R_OK)==0){
                motion268=3;
                const bool verified=verifyDma284();
                if(FILE* f=reportIo.open("jk-diag286-config.csv","w")){
                    reportIo.print(f,"dma_verified,buffered_audio,status\n%u,%u,%s\n",unsigned(verified),unsigned(music.buffered()),verified&&music.buffered()?"candidate":"blocked");reportIo.close(f);
                }
                if(verified&&music.buffered()&&!cancel253()){
                    dmaUpload284=true;
                    mark222("smooth286","begin");runPhysicalTransitions282(*content,campaign,zones,music,true,true);mark222("smooth286","returned");
                    dmaUpload284=false;
                }
            }
            else if(access("data/hot-room-audit285.txt",R_OK)==0){
                motion268=3;
                const bool verified=verifyDma284();
                if(FILE* f=reportIo.open("jk-diag285-dma.csv","w")){
                    reportIo.print(f,"bytes,verified,status\n%u,%u,%s\n",unsigned(perf212::pageBytes),unsigned(verified),verified?"verified_native_copy":"blocked_dma");reportIo.close(f);
                }
                if(verified&&!cancel253()){
                    dmaUpload284=true;focus253=true;compare259=true;compareAll261=true;
                    // Silence the mixer for this targeted GPU isolation test.
                    music.stop();sceKernelDelayThread(800000);
                    mark222("hot285","begin");runPerf212(*content,campaign,music,hasForeground,stats,true);
                    mark222("hot285",perfBenchStatus212==1?"processed":"incomplete");
                    dmaUpload284=false;focus253=false;compare259=false;compareAll261=false;
                }
            }
            else if(access("data/upload-audit284.txt",R_OK)==0){
                motion268=3;
                const bool verified=verifyDma284();
                if(FILE* f=reportIo.open("jk-diag284-dma.csv","w")){
                    reportIo.print(f,"bytes,verified,status\n%u,%u,%s\n",unsigned(perf212::pageBytes),unsigned(verified),verified?"verified_native_copy":"blocked_dma");reportIo.close(f);
                }
                if(verified&&!cancel253()){
                    dmaUpload284=true;
                    mark222("upload284","begin");runPhysicalTransitions282(*content,campaign,zones,music,true,true);mark222("upload284","returned");
                    dmaUpload284=false;
                }
            }
            else if(access("data/upward-audit283.txt",R_OK)==0){
                motion268=3;mark222("upward283","begin");runPhysicalTransitions282(*content,campaign,zones,music,true);mark222("upward283","returned");
            }
            else if(access("data/physical-full282.txt",R_OK)==0){
                motion268=3;
                mark222("physical282_transitions","begin");runPhysicalTransitions282(*content,campaign,zones,music);mark222("physical282_transitions","returned");
                if(!cancel253()&&scePowerGetBatteryLifePercent()>15&&scePowerGetBatteryTemp()<45){
                    focus253=true;compare259=true;compareAll261=true;release281=true;
                    mark222("physical282_visual","begin");runPerf212(*content,campaign,music,hasForeground,stats);mark222("physical282_visual","returned");
                    release281=false;compare259=false;compareAll261=false;focus253=false;
                }
                if(!cancel253()&&scePowerGetBatteryLifePercent()>15&&scePowerGetBatteryTemp()<45){mark222("physical282_stress","begin");runStress266(*content,music);runAudit256(*content);mark222("physical282_stress","returned");}
                if(!cancel253()&&scePowerGetBatteryLifePercent()>15&&scePowerGetBatteryTemp()<45){mark222("physical282_content","begin");runNpcTriggerAudit(*content,music);runRing276(*content,music);runInventoryPersistence259(*content);runMenu277(*content,music);mark222("physical282_content","returned");}
                if(!cancel253()&&scePowerGetBatteryLifePercent()>15&&scePowerGetBatteryTemp()<45){mark222("physical282_audio_ending","begin");runAudio266(campaign,zones,music);runEndingRun260(*content,music);mark222("physical282_audio_ending","returned");}
            }
            else if(access("data/release-audit281.txt",R_OK)==0){
                motion268=3;focus253=true;compare259=true;compareAll261=true;release281=true;
                mark222("release281_hybrid","begin");runPerf212(*content,campaign,music,hasForeground,stats);
                mark222("release281_hybrid",perfBenchStatus212==1?"processed":"incomplete");
                release281=false;compareAll261=false;compare259=false;focus253=false;
                if(!cancel253()){mark222("release281_transitions","begin");transitions233(*content,music,hasForeground,stats,0,true);mark222("release281_transitions","returned");}
                if(!cancel253()){mark222("release281_sustain","begin");runSustain281(*content,campaign,zones,music);mark222("release281_sustain","returned");}
                if(!cancel253()){mark222("release281_reference","begin");const bool replay=runFocused253(*content,campaign,music,hasForeground,stats,false);mark222("release281_reference",replay?"processed":"incomplete");}
                if(!cancel253()){mark222("release281_falls","begin");runAudit256(*content);mark222("release281_falls","returned");}
                if(!cancel253()){mark222("release281_stress","begin");runStress266(*content,music);mark222("release281_stress","returned");}
                if(!cancel253()){mark222("release281_audio","begin");runAudio266(campaign,zones,music);
                    if(FILE* f=reportIo.open("jk-diag275-speech.csv","w")){
                        const int accepted=speechSamples275?speak275():-1;
                        reportIo.print(f,"samples,channels,api_result,status\n%u,%u,%d,%s\n",speechSamples275,unsigned(speechChannels275[0]>=0)+unsigned(speechChannels275[1]>=0),accepted,accepted>=0?"accepted":speechSamples275?"blocked_audio":"blocked_missing_cue");
                        reportIo.close(f);
                    }mark222("release281_audio","returned");}
                if(!cancel253()){mark222("release281_content","begin");runContent258();runInventoryPersistence259(*content);runRing276(*content,music);mark222("release281_content","returned");}
                if(!cancel253()){mark222("release281_ending","begin");runEndingIntegration259(*content,music);runEndingRun260(*content,music);runOutfits281(*content,music);mark222("release281_ending","returned");}
                if(!cancel253()){mark222("release281_presentation","begin");runMenu277(*content,music);runPresentation272(*content,music);runDelta275(*content,music);mark222("release281_presentation","returned");}
                mark222("release281",cancel253()?"cancelled":"returned_inspect_cases");
            }
            else if(access("data/physical-opt280.txt",R_OK)==0){
                motion268=3;focus253=true;compare259=true;compareAll261=true;physical280=true;
                mark222("physical280_all_rooms","begin");runPerf212(*content,campaign,music,hasForeground,stats);
                mark222("physical280_all_rooms",perfBenchStatus212==1?"processed":"incomplete");
                physical280=false;compareAll261=false;compare259=false;focus253=false;
            }
            else if(access("data/npc-trigger-audit.txt",R_OK)==0){
                mark222("npc_trigger_audit","begin");runNpcTriggerAudit(*content,music);mark222("npc_trigger_audit","returned");
            }
            else if(access("data/ui-audit279.txt",R_OK)==0){
                motion268=3;mark222("ui279","begin");runMenu277(*content,music);mark222("ui279","returned");
            }
            else if(access("data/ring-audit276.txt",R_OK)==0){
                mark222("ring276","begin");runRing276(*content,music);mark222("ring276","returned");
            }
            else if(access("data/delta-audit275.txt",R_OK)==0){
                if(FILE* f=reportIo.open("jk-diag275-speech.csv","w")){
                    const int accepted=speechSamples275?speak275():-1;
                    reportIo.print(f,"samples,channels,api_result,status\n%u,%u,%d,%s\n",speechSamples275,unsigned(speechChannels275[0]>=0)+unsigned(speechChannels275[1]>=0),accepted,accepted>=0?"accepted":speechSamples275?"blocked_audio":"blocked_missing_cue");
                    reportIo.close(f);
                }
                mark222("delta275","begin");runDelta275(*content,music);mark222("delta275","returned");
            }
            else if(access("data/campaign-audit274.txt",R_OK)==0){
                mark222("audit274_reference","begin");const bool replay=runFocused253(*content,campaign,music,hasForeground,stats,false);mark222("audit274_reference",replay?"processed":"incomplete");
                if(!cancel253()){mark222("audit274_falls","begin");runAudit256(*content);mark222("audit274_falls","returned");}
                if(!cancel253()){motion268=3;mark222("audit274_rooms","begin");runStress266(*content,music);mark222("audit274_rooms","returned");}
                if(!cancel253()){mark222("audit274_presentation","begin");runPresentation272(*content,music);runExtra221(*content,campaign,zones,music,sfxChannel10,true);mark222("audit274_presentation","returned");}
                if(!cancel253()){mark222("audit274_audio","begin");runAudio266(campaign,zones,music);mark222("audit274_audio","returned");}
                if(!cancel253()){mark222("audit274_content","begin");runContent258();runInventoryPersistence259(*content);mark222("audit274_content","returned");}
                if(!cancel253()){mark222("audit274_ending","begin");runEndingIntegration259(*content,music);runEndingRun260(*content,music);mark222("audit274_ending","returned");}
            }
            else if(access("data/presentation-sweep272.txt",R_OK)==0){
                mark222("presentation272","begin");runPresentation272(*content,music);mark222("presentation272","returned");
                if(!cancel253()){mark222("presentation272_content","begin");runExtra221(*content,campaign,zones,music,sfxChannel10,true);runContent258();runInventoryPersistence259(*content);mark222("presentation272_content","returned");}
            }
            else if(access("data/motion-sweep268.txt",R_OK)==0){
                mark222("motion268_visual","begin");runMotion268(*content,music);mark222("motion268_visual","returned");
                if(!cancel253()){mark222("motion268_content","begin");runContent258();runInventoryPersistence259(*content);mark222("motion268_content","returned");}
            }
            else if(access("data/final-sweep266.txt",R_OK)==0){
                mark222("final266_stress","begin");runStress266(*content,music);mark222("final266_stress","returned");
                if(!cancel253()){mark222("final266_audio","begin");runAudio266(campaign,zones,music);mark222("final266_audio","returned");}
                if(!cancel253()){mark222("final266_black","begin");runBlackAB266(*content,music);mark222("final266_black","returned");}
                if(!cancel253()){mark222("final266_ending_samples","begin");runEndingIntegration259(*content,music);mark222("final266_ending_samples","returned");}
                if(!cancel253()){mark222("final266_ending_run","begin");runEndingRun260(*content,music);mark222("final266_ending_run","returned");}
                if(!cancel253()){mark222("final266_presentation","begin");runExtra221(*content,campaign,zones,music,sfxChannel10,true);mark222("final266_presentation","returned");}
            }
            else if(access("data/physics-sweep265.txt",R_OK)==0){
                mark222("physics265_reference","begin");const bool replay=runFocused253(*content,campaign,music,hasForeground,stats,false);mark222("physics265_reference",replay?"processed":"incomplete");
                if(!cancel253()){mark222("physics265_falls","begin");runAudit256(*content);mark222("physics265_falls","returned");}
                if(!cancel253()){mark222("physics265_alpha","begin");focus253=true;compare259=true;repair263=true;runPerf212(*content,campaign,music,hasForeground,stats);repair263=false;compare259=false;focus253=false;mark222("physics265_alpha",perfBenchStatus212==1?"processed":"incomplete");}
                if(!cancel253()){mark222("physics265_content","begin");runContent258();runInventoryPersistence259(*content);mark222("physics265_content","returned");}
            }
            else if(access("data/hardware-sweep264.txt",R_OK)==0){
                motion268=3;
                // Performance first: screenshot I/O must not block the physical measurements.
                mark222("hardware264_alpha_repair","begin");focus253=true;compare259=true;repair263=true;
                runPerf212(*content,campaign,music,hasForeground,stats);
                repair263=false;mark222("hardware264_alpha_repair",perfBenchStatus212==1?"processed":"incomplete");
                if(!cancel253()){
                    mark222("hardware264_aba","begin");hardware264=true;
                    runPerf212(*content,campaign,music,hasForeground,stats);
                    hardware264=false;mark222("hardware264_aba",perfBenchStatus212==1?"processed":"incomplete");
                }
                focus253=false;compare259=false;
                if(!cancel253()){mark222("ui279","begin");runMenu277(*content,music);mark222("ui279","returned");}
                // Inventory persistence already passed on this physical PSP.
            }
            else if(access("data/candidate-sweep263.txt",R_OK)==0){
                mark222("candidate263_all_rooms","begin");focus253=true;compare259=true;compareAll261=true;candidate263=true;
                runPerf212(*content,campaign,music,hasForeground,stats);
                candidate263=false;compareAll261=false;mark222("candidate263_all_rooms","returned");
                if(!cancel253()){mark222("candidate263_alpha_repair","begin");repair263=true;
                    runPerf212(*content,campaign,music,hasForeground,stats);
                    repair263=false;mark222("candidate263_alpha_repair","returned");}
                compare259=false;focus253=false;
                if(!cancel253()){mark222("candidate263_transitions","begin");transitions233(*content,music,hasForeground,stats,1);mark222("candidate263_transitions","returned");}
                if(!cancel253()){mark222("candidate263_inventory","begin");runInventoryPersistence259(*content);mark222("candidate263_inventory","returned");}
            }
            else if(access("data/optimization-sweep262.txt",R_OK)==0){
                mark222("opt262_credit_ab","begin");runCreditAB262(*content,music);mark222("opt262_credit_ab","returned");
                if(!cancel253()){
                    mark222("opt262_matrix","begin");focus253=true;compare259=true;matrix262=true;
                    runPerf212(*content,campaign,music,hasForeground,stats);
                    matrix262=false;compare259=false;focus253=false;mark222("opt262_matrix","returned");
                }
            }
            else if(access("data/release-sweep261.txt",R_OK)==0){
                mark222("release261_credits","begin");runEndingIntegration259(*content,music);mark222("release261_credits","returned");
                if(!cancel253()){mark222("release261_ending","begin");runEndingRun260(*content,music);mark222("release261_ending","returned");}
                if(!cancel253()){
                    mark222("release261_all_rooms","begin");focus253=true;compare259=true;compareAll261=true;
                    runPerf212(*content,campaign,music,hasForeground,stats);
                    compareAll261=false;compare259=false;focus253=false;mark222("release261_all_rooms","returned");
                }
                if(!cancel253()){mark222("release261_presentation","begin");runExtra221(*content,campaign,zones,music,sfxChannel10,true);mark222("release261_presentation","returned");}
            }
            else if(access("data/ending-run260.txt",R_OK)==0){
                mark222("ending_run260","begin");runEndingRun260(*content,music);mark222("ending_run260","returned");
            }
            else if(access("data/ending-integration259.txt",R_OK)==0){
                mark222("ending_integration259","begin");runEndingIntegration259(*content,music);mark222("ending_integration259","returned");
            }
            else if(access("data/parity-sweep259.txt",R_OK)==0){
                mark222("parity259_inventory","begin");runInventoryPersistence259(*content);mark222("parity259_inventory","returned");
                if(!cancel253()){mark222("parity259_ab","begin");focus253=true;compare259=true;runPerf212(*content,campaign,music,hasForeground,stats);compare259=false;focus253=false;mark222("parity259_ab","returned");}
            }
            else if(access("data/development-sweep258.txt",R_OK)==0){
                mark222("sweep_sky","begin");runCameraPreview257(*content,true,false,true);mark222("sweep_sky","returned");
                if(!cancel253()){mark222("sweep_sequence","begin");runCameraPreview257(*content,true,true,true);mark222("sweep_sequence","returned");}
                if(!cancel253()){
                    FILE* support=reportIo.open("jk-diag258-support.csv","w");
                    if(support){replay253::support254(support,content->pack.world);reportIo.close(support);}
                    mark222("sweep_save_npc_falls","begin");runAudit256(*content);mark222("sweep_save_npc_falls","returned");
                    if(!cancel253()){mark222("sweep_content","begin");runContent258();mark222("sweep_content","returned");}
                }
                if(!cancel253()){mark222("sweep_render","begin");focus253=true;runPerf212(*content,campaign,music,hasForeground,stats);focus253=false;mark222("sweep_render","returned");}
                if(!cancel253()){mark222("sweep_presentation","begin");runExtra221(*content,campaign,zones,music,sfxChannel10,true);mark222("sweep_presentation","returned");}
            }
            else if(access("data/actor-preview257.txt",R_OK)==0){mark222("actor_preview257","begin");runCameraPreview257(*content,true);mark222("actor_preview257","returned");}
            else if(access("data/camera-preview257.txt",R_OK)==0){mark222("camera_preview257","begin");runCameraPreview257(*content);mark222("camera_preview257","returned");}
            else
            #endif
            if(access("data/presentation257.txt",R_OK)==0){mark222("presentation257","begin");runExtra221(*content,campaign,zones,music,sfxChannel10,true);mark222("presentation257","returned");}
            else if(access("data/full-regression253.txt",R_OK)==0){
            mark222("render","begin");runPerf212(*content,campaign,music,hasForeground,stats);mark222("render","returned");
            if(perfBenchStatus212==1){mark222("transitions","begin");transitions233(*content,music,hasForeground,stats);mark222("transitions","returned");}
            mark222("extras","begin");runExtra221(*content,campaign,zones,music,sfxChannel10);mark222("extras","returned");
            }else{mark222("parity253","begin");bool completed=runFocused253(*content,campaign,music,hasForeground,stats);mark222("parity253",completed?"processed":"incomplete");if(completed&&!cancel253()){progress222("FALLS / SAVE FAULTS",80);runAudit256(*content);mark222("extras256","begin");runExtra221(*content,campaign,zones,music,sfxChannel10);mark222("extras256","returned");}}
        }else {int f=open("jk-diag250-preflight-error.txt",O_WRONLY|O_CREAT|O_EXCL,0666);if(f>=0){Hardware16::writeFormat(f,"Expected full campaign 4, terrain and original profile; no benchmark.\n");close(f);}}
}

