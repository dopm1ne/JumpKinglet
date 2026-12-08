# Architecture

JumpKinglet separates deterministic gameplay from native PSP presentation, resources and storage. The PSP runs C++17 code; offline tools prepare data on the host computer.

| Module | Responsibility |
| --- | --- |
| [Core](../src/core/) | Fixed-step movement, collision, terrain and special surfaces. |
| [Game](../src/game/) | Session state, input, animation, dialogue, campaign events and ending. |
| [Render](../src/render/) | sceGu submission, textures, VRAM pages, parallax, menus and HUD. |
| [Resources](../src/resources/) | Pack validation, bounded reads, terrain and room streaming. |
| [Audio](../src/audio/) | PCM/ADPCM decoding, buffered music and sound effects. |
| [Storage](../src/storage/) | Checkpoints, configuration, statistics and background save writes. |
| [Platform](../src/platform/) | File I/O, worker threads and PSP-specific services. |
| [Diagnostics](../src/diagnostics/) | Measurement, regression probes and isolated developer suites. |

## Runtime entry point

`src/game/psp_main.cpp` owns native initialization, the main loop and shutdown. Private include fragments share its implementation scope; they are not independently compiled modules.

| Fragment | Responsibility |
| --- | --- |
| `src/game/psp_runtime/diagnostic_state.inc` | Diagnostic lifecycle and controls |
| `src/game/psp_runtime/session_state.inc` | Input, settings, save state and callbacks |
| `src/render/psp_runtime/texture_residency.inc` | DMA, VRAM and texture residency |
| `src/render/psp_runtime/scene.inc` | Scene layers, actors, NPCs and weather |
| `src/render/psp_runtime/text_and_dialogue.inc` | Text, dialogue and location labels |
| `src/render/psp_runtime/menus.inc` | Menu composition and navigation |
| `src/render/psp_runtime/frame.inc` | HUD, overlays and frame submission |

## Runtime contracts

- Maintain the fixed-step simulation and the on-disk save and pack layouts.
- The room and texture workers write only their pending slots. The game thread excludes these slots from demand selection and reads worker results after completion. Each concurrent file reader owns its seek state.
- Workers write back texture ranges before publishing them. The renderer finishes the GE list before reusing any sampled slot. The DMA upload path requires 64-byte alignment of the source, destination and size, with an uncached CPU copy as fallback.
- The two 512 × 272 RGB565 framebuffers and three swizzled 384 KiB pages reserve 1,736,704 bytes of eDRAM. Indexed textures can reuse the first two page slots. The third slot holds the foreground.
- The simulated position determines the room used for streaming, culling and the sprite's room-local origin. Apply the visual sprite offset after choosing that room.
- Keep the frame loop free of new heap allocation and avoid unnecessary I/O.
- Preserve save recovery safeguards and separate diagnostic data from normal saves.
- JK_DEV_TOOLS controls the native Developer Center, developer panel and diagnostic suites. The default PSP build emits only the game target. Build JKBench explicitly for standalone GU measurements. Python runs on the host.

See [binary formats](FORMATS.md) and [testing](TESTING.md) before changing these contracts.
