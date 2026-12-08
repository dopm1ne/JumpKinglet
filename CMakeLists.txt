cmake_minimum_required(VERSION 3.20)

project(JumpKinglet LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(JK_OPT "O2" CACHE STRING "Compiler optimization variant: O2, O3, Os")
set_property(CACHE JK_OPT PROPERTY STRINGS O2 O3 Os)
if(NOT JK_OPT MATCHES "^(O2|O3|Os)$")
    message(FATAL_ERROR "Unsupported JK_OPT")
endif()
option(JK_DEV_TOOLS "Enable isolated developer panel" OFF)
set(JK_SOURCE_COMMIT "unknown" CACHE STRING "Source commit for diagnostic provenance")
if(NOT JK_SOURCE_COMMIT MATCHES "^[0-9a-f]+$|^unknown$")
    message(FATAL_ERROR "Invalid source commit")
endif()
option(JK_EMBED_DEMO "Embed legacy test campaign in PSP executable (development only)" OFF)
if(JK_EMBED_DEMO AND NOT JK_DEV_TOOLS)
    message(FATAL_ERROR "JK_EMBED_DEMO requires JK_DEV_TOOLS")
endif()
option(JK_LTO "Experimental link-time optimization" OFF)
option(JK_WARNINGS_AS_ERRORS "Treat native compiler warnings as errors" OFF)
if(JK_WARNINGS_AS_ERRORS)
    add_compile_options(-Werror)
endif()
if(JK_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT jk_ipo OUTPUT jk_ipo_error LANGUAGES CXX)
    if(NOT jk_ipo)
        message(FATAL_ERROR "LTO unsupported: ${jk_ipo_error}")
    endif()
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()
include_directories(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/render"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/audio"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/resources"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/storage"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/platform"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/diagnostics"
)
add_library(platformer STATIC src/core/simulation.cpp)
target_compile_options(platformer PRIVATE -${JK_OPT} -Wall -Wextra)
add_library(dialogue20 STATIC src/game/dialogue.cpp)
target_compile_options(dialogue20 PRIVATE -${JK_OPT} -Wall -Wextra)

if(PSP)
    set(jumpkinglet_pbp_version "01.00")
    set(jumpkinglet_release "1.0.0")
    string(REGEX REPLACE "^0?([0-9]+)\\.0?([0-9]+)$" "\\1;\\2"
           jumpkinglet_version_parts "${jumpkinglet_pbp_version}")
    list(GET jumpkinglet_version_parts 0 jumpkinglet_major)
    list(GET jumpkinglet_version_parts 1 jumpkinglet_minor)
    set(jumpkinglet_object "")
    if(JK_EMBED_DEMO)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(jumpkinglet_assets "${CMAKE_CURRENT_SOURCE_DIR}/assets/jumpkinglet")
    set(jumpkinglet_object "${CMAKE_CURRENT_BINARY_DIR}/jumpkinglet-assets.o")
    add_custom_command(
        OUTPUT "${jumpkinglet_object}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_campaign07.py"
                jumpkinglet-demo.pack
        COMMAND "${CMAKE_OBJCOPY}" -I binary -O elf32-littlemips -B mips
                --rename-section .data=.rodata,alloc,load,readonly,data,contents
                jumpkinglet-demo.pack "${jumpkinglet_object}"
        DEPENDS tools/build_campaign07.py tools/pack_assets.py tools/png_image.py tools/convert_xnb_texture.py tools/inventory_assets.py "${jumpkinglet_assets}/manifest.json"
                "${jumpkinglet_assets}/knight.tga.gz" "${jumpkinglet_assets}/jump.wav" "${jumpkinglet_assets}/land.wav"
                "${jumpkinglet_assets}/room-0.tga.gz" "${jumpkinglet_assets}/room-0.txt"
                "${jumpkinglet_assets}/room-1.tga.gz" "${jumpkinglet_assets}/room-1.txt"
                "${jumpkinglet_assets}/room-2.tga.gz" "${jumpkinglet_assets}/room-2.txt"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        VERBATIM)
    set_source_files_properties("${jumpkinglet_object}" PROPERTIES GENERATED TRUE EXTERNAL_OBJECT TRUE)
    endif()
    add_executable(JKBench EXCLUDE_FROM_ALL src/diagnostics/benchmark_main.cpp)
    add_executable(JumpKinglet
        src/game/psp_main.cpp
        src/platform/psp_frame_capture.cpp
        src/platform/psp_sidecar_io.cpp
        src/render/psp_ending_renderer.cpp
        src/render/psp_credits_renderer.cpp
        src/render/psp_effects.cpp
        src/render/psp_text_renderer.cpp
        src/render/psp_menu_details.cpp
        src/resources/asset_pack.cpp
        src/storage/checkpoint.cpp
        "${jumpkinglet_object}")
    if(JK_DEV_TOOLS)
        target_sources(JumpKinglet PRIVATE
            src/diagnostics/psp_audio_audit.cpp
            src/diagnostics/psp_developer_center.cpp
            src/diagnostics/reference_audit.cpp)
    endif()
    target_compile_definitions(JumpKinglet PRIVATE
        JUMPKINGLET_MAJOR=${jumpkinglet_major} JUMPKINGLET_MINOR=${jumpkinglet_minor}
        JUMPKINGLET_VERSION="${jumpkinglet_release}" JK_SOURCE_COMMIT="${JK_SOURCE_COMMIT}" JK_DEV_TOOLS=$<BOOL:${JK_DEV_TOOLS}> JK_EMBED_DEMO=$<BOOL:${JK_EMBED_DEMO}> JK_PSP_IO=1)

    foreach(target JKBench JumpKinglet)
        target_compile_options(${target} PRIVATE -${JK_OPT} -Wall -Wextra)
        target_link_libraries(${target} PRIVATE pspgu pspge pspdisplay pspctrl psppower)
    endforeach()
    target_link_libraries(JumpKinglet PRIVATE platformer dialogue20 pspaudio pspdebug pspdmac)

    create_pbp_file(TARGET JKBench TITLE "JKBench Native GU" VERSION 00.02)
    if(JK_DEV_TOOLS)
        set(jumpkinglet_xmb_title "JK1000 BENCH")
    else()
        set(jumpkinglet_xmb_title "JumpKinglet")
    endif()
    create_pbp_file(TARGET JumpKinglet TITLE "${jumpkinglet_xmb_title}" VERSION "${jumpkinglet_pbp_version}"
                    OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/game")
    # The SDK macro packages at link time. Declare its byproduct so Ninja can recover it.
    add_custom_command(TARGET JumpKinglet POST_BUILD
        BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/game/EBOOT.PBP"
        COMMAND "${CMAKE_COMMAND}" -E echo "JumpKinglet EBOOT.PBP packaged"
        VERBATIM)
else()
    add_executable(jumpkinglet_benchmark tools/bench_campaign.cpp src/resources/asset_pack.cpp)
    target_include_directories(jumpkinglet_benchmark PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(jumpkinglet_benchmark PRIVATE -Wall -Wextra)
    target_link_libraries(jumpkinglet_benchmark PRIVATE platformer)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(author_credit_tests tests/author_credit_tests.cpp)
        target_compile_options(author_credit_tests PRIVATE -Wall -Wextra)
        add_test(NAME author_credit_identity COMMAND author_credit_tests)
        add_executable(input_mapping_tests tests/input_mapping_tests.cpp)
        target_compile_options(input_mapping_tests PRIVATE -Wall -Wextra)
        add_test(NAME input_mapping_equivalence COMMAND input_mapping_tests)
        # Legacy assertion-based regressions must execute in Release too.
        # New tests should use test_check.hpp, which is independent of NDEBUG.
        add_compile_options(-UNDEBUG)
        add_executable(polish256_tests tests/victory_presentation_tests.cpp)
        target_include_directories(polish256_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(polish256_tests PRIVATE platformer)
        add_test(NAME polish256_core COMMAND polish256_tests)
        add_executable(dev255_tests tests/developer_panel_tests.cpp)
        target_include_directories(dev255_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(dev255_tests PRIVATE platformer)
        add_test(NAME developer255_core COMMAND dev255_tests)
        add_executable(outfit251_tests tests/outfits_tests.cpp)
        target_include_directories(outfit251_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME outfit251_core COMMAND outfit251_tests)
        add_executable(dust_state_tests tests/dust_state_tests.cpp)
        target_compile_options(dust_state_tests PRIVATE -Wall -Wextra)
        add_test(NAME dust_state COMMAND dust_state_tests)
        add_executable(reference_header_tests tests/reference_header_tests.cpp src/diagnostics/reference_audit.cpp)
        target_compile_options(reference_header_tests PRIVATE -Wall -Wextra)
        target_link_libraries(reference_header_tests PRIVATE platformer)
        add_test(NAME reference_header_and_geometry COMMAND reference_header_tests)
        add_executable(parity253_tests tests/reference_physics_tests.cpp)
        target_include_directories(parity253_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(parity253_tests PRIVATE platformer)
        add_test(NAME parity253_core COMMAND parity253_tests)
        add_executable(parity253_replay tests/reference_replay_runner.cpp)
        add_executable(long_reference_replay tests/long_reference_replay.cpp)
        add_executable(long_reference_input_tests tests/long_reference_input_tests.cpp)
        target_compile_options(long_reference_input_tests PRIVATE -Wall -Wextra)
        add_test(NAME long_reference_input COMMAND long_reference_input_tests)
        target_link_libraries(long_reference_replay PRIVATE platformer)
        target_include_directories(parity253_replay PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(parity253_replay PRIVATE platformer)
        add_executable(hud252_tests tests/hud_tests.cpp)
        target_include_directories(hud252_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        # This test and the parallax migration test write the same options filenames.
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/hud-test")
        add_test(NAME hud252_core COMMAND hud252_tests
                 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/hud-test")
        add_executable(physics250_tests tests/physics_profiles_tests.cpp)
        target_include_directories(physics250_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(physics250_tests PRIVATE platformer)
        add_test(NAME physics250_core COMMAND physics250_tests)
        add_executable(content240_tests tests/campaign_content_tests.cpp)
        target_include_directories(content240_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME content240_core COMMAND content240_tests)
        add_executable(perf233_tests tests/streaming_budget_tests.cpp)
        target_include_directories(perf233_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME perf233_core COMMAND perf233_tests)
        add_executable(perf232_tests tests/runtime_budget_tests.cpp)
        target_include_directories(perf232_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME perf232_core COMMAND perf232_tests)
        add_executable(clut231_tests tests/texture_palette_tests.cpp)
        target_include_directories(clut231_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME clut231_core COMMAND clut231_tests)
        add_executable(perf230_tests tests/performance_profile_tests.cpp)
        target_include_directories(perf230_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        find_package(Threads REQUIRED)
        target_link_libraries(perf230_tests PRIVATE platformer Threads::Threads)
        add_test(NAME perf230_core COMMAND perf230_tests)
        add_executable(fidelity022_tests tests/reference_rules_tests.cpp)
        target_include_directories(fidelity022_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(fidelity022_tests PRIVATE platformer)
        add_test(NAME fidelity022_core COMMAND fidelity022_tests)
        add_executable(diagnostic221_tests tests/automated_diagnostics_tests.cpp)
        target_include_directories(diagnostic221_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(diagnostic221_tests PRIVATE platformer)
        add_test(NAME diagnostic221_core COMMAND diagnostic221_tests)
        add_executable(perf212_tests tests/performance_probe_tests.cpp)
        target_include_directories(perf212_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(perf212_tests PRIVATE platformer)
        add_test(NAME perf212_core COMMAND perf212_tests)
        add_executable(reference210_tests tests/raven_reference_tests.cpp)
        target_include_directories(reference210_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(reference210_tests PRIVATE platformer)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/reference210-test")
        add_test(NAME reference210_core COMMAND reference210_tests WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/reference210-test")
        add_executable(file_reader_tests tests/file_reader_tests.cpp)
        target_compile_options(file_reader_tests PRIVATE -Wall -Wextra)
        add_test(NAME resource_file_reader COMMAND file_reader_tests)
        add_executable(diagnostic_report_io_tests tests/diagnostic_report_io_tests.cpp)
        target_compile_options(diagnostic_report_io_tests PRIVATE -Wall -Wextra)
        add_test(NAME diagnostic_report_io COMMAND diagnostic_report_io_tests)
        add_executable(audio_format_tests tests/audio_format_tests.cpp)
        target_compile_options(audio_format_tests PRIVATE -Wall -Wextra)
        add_test(NAME audio_format_and_queue COMMAND audio_format_tests)
        add_executable(engineering_io_tests tests/engineering_io_tests.cpp)
        target_compile_options(engineering_io_tests PRIVATE -Wall -Wextra)
        add_test(NAME engineering_io COMMAND engineering_io_tests)
        add_executable(vram_pages_tests tests/vram_pages_tests.cpp)
        target_compile_options(vram_pages_tests PRIVATE -Wall -Wextra)
        add_test(NAME vram_pages COMMAND vram_pages_tests)
        add_executable(developer_center_tests tests/developer_center_tests.cpp)
        add_test(NAME developer_center_core COMMAND developer_center_tests)
        add_executable(menu_details_tests tests/menu_details_tests.cpp src/render/psp_menu_details.cpp)
        add_test(NAME menu_details_core COMMAND menu_details_tests)
        add_executable(pause_layers_tests tests/pause_layers_tests.cpp)
        target_link_libraries(pause_layers_tests PRIVATE platformer)
        add_test(NAME pause_layers COMMAND pause_layers_tests)
        add_executable(ui202_tests tests/menu_layout_tests.cpp)
        target_include_directories(ui202_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME ui202_menu COMMAND ui202_tests)
        add_executable(ui201_tests tests/dialogue_ui_tests.cpp)
        target_include_directories(ui201_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(ui201_tests PRIVATE dialogue20)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/ui201-test")
        add_test(NAME ui201_core COMMAND ui201_tests WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/ui201-test")
        add_executable(fidelity20_tests tests/main_babe_state_tests.cpp)
        target_include_directories(fidelity20_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(fidelity20_tests PRIVATE dialogue20 platformer)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fidelity20-test")
        add_test(NAME fidelity20_core COMMAND fidelity20_tests
                 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fidelity20-test")
        add_executable(parallax19_tests tests/parallax_tests.cpp)
        target_include_directories(parallax19_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/parallax-test")
        add_test(NAME parallax19_core COMMAND parallax19_tests
                 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/parallax-test")
        add_executable(presentation_safety_tests tests/presentation_safety_tests.cpp)
        target_link_libraries(presentation_safety_tests PRIVATE platformer)
        add_test(NAME presentation_safety COMMAND presentation_safety_tests)
        add_executable(animation18_tests tests/character_animation_tests.cpp)
        target_include_directories(animation18_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(animation18_tests PRIVATE platformer)
        add_test(NAME animation18_core COMMAND animation18_tests)
        add_executable(polish17_tests tests/gameplay_presentation_tests.cpp)
        target_include_directories(polish17_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(polish17_tests PRIVATE platformer)
        add_test(NAME polish17_core COMMAND polish17_tests)
        add_executable(hardware16_tests tests/hardware_capture_tests.cpp)
        target_include_directories(hardware16_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME hardware16_core COMMAND hardware16_tests)
        add_executable(profiles15_tests tests/profile_store_tests.cpp)
        target_include_directories(profiles15_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(profiles15_tests PRIVATE platformer)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/profiles15-test")
        add_test(NAME profiles15_core COMMAND profiles15_tests WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/profiles15-test")
        add_executable(safety14_tests tests/save_safety_tests.cpp)
        target_include_directories(safety14_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(safety14_tests PRIVATE platformer)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/safety14-test")
        add_test(NAME safety14_core COMMAND safety14_tests WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/safety14-test")
        add_executable(experience13_tests tests/game_session_tests.cpp)
        target_include_directories(experience13_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(experience13_tests PRIVATE platformer)
        add_test(NAME experience13_core COMMAND experience13_tests)
        add_executable(performance12_tests tests/streaming_tests.cpp src/resources/asset_pack.cpp)
        target_include_directories(performance12_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(performance12_tests PRIVATE platformer)
        add_test(NAME performance12_core COMMAND performance12_tests)
        add_executable(platformer_tests tests/simulation_tests.cpp src/resources/asset_pack.cpp)
        target_include_directories(platformer_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_compile_options(platformer_tests PRIVATE -Wall -Wextra)
        target_link_libraries(platformer_tests PRIVATE platformer)
        add_test(NAME platformer_physics COMMAND platformer_tests)
        add_executable(diagnostics_tests tests/diagnostics_tests.cpp)
        target_include_directories(diagnostics_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_compile_options(diagnostics_tests PRIVATE -Wall -Wextra)
        add_test(NAME diagnostics_windows COMMAND diagnostics_tests)

        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        add_test(NAME localization_import COMMAND "${Python3_EXECUTABLE}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/localization_test.py"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tools/import_localization.py")
        add_test(NAME authorized_campaign_07 COMMAND "${Python3_EXECUTABLE}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/campaign07_test.py"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_campaign07.py" $<TARGET_FILE:platformer_tests>)
        add_executable(asset_pack_tests tests/asset_pack_tests.cpp src/resources/asset_pack.cpp)
        target_include_directories(asset_pack_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_compile_options(asset_pack_tests PRIVATE -Wall -Wextra)
        target_link_libraries(asset_pack_tests PRIVATE platformer)
        add_executable(checkpoint_tests tests/checkpoint_tests.cpp src/storage/checkpoint.cpp)
        target_include_directories(checkpoint_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_compile_options(checkpoint_tests PRIVATE -Wall -Wextra)
        target_link_libraries(checkpoint_tests PRIVATE platformer)
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/checkpoint-test")
        add_test(NAME checkpoints COMMAND checkpoint_tests
                 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/checkpoint-test")
        add_test(NAME asset_inventory COMMAND "${Python3_EXECUTABLE}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/inventory_test.py"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tools/inventory_assets.py")
        add_test(NAME xnb_texture COMMAND "${Python3_EXECUTABLE}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/xnb_texture_test.py"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tools/convert_xnb_texture.py")
        add_test(NAME asset_pack COMMAND "${Python3_EXECUTABLE}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/asset_pack_test.py"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tools/pack_assets.py" $<TARGET_FILE:asset_pack_tests>
                 "${CMAKE_CURRENT_SOURCE_DIR}/tools/convert_xnb_texture.py")
    endif()
endif()
