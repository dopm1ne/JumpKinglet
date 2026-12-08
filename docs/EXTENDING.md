# Extending the engine

Choose the smallest module that owns the behavior. Keep the native game and host tools separate.

| Change | Entry point | Verify |
| --- | --- | --- |
| Jump, collision, surfaces | [simulation.cpp](../src/core/simulation.cpp) | Simulation and reference physics tests |
| Input aliases and accessibility | [input_mapping.hpp](../src/core/input_mapping.hpp), [settings.hpp](../src/storage/settings.hpp) | Input mapping equivalence and settings regressions |
| Menus and HUD | [menu_layout.hpp](../src/render/menu_layout.hpp), [hud.hpp](../src/render/hud.hpp) | Menu layout and HUD tests; native screenshots |
| Dialogue and game state | [dialogue.hpp](../src/game/dialogue.hpp), [game_session.hpp](../src/game/game_session.hpp) | Dialogue and session tests |
| Streaming | [room_stream.hpp](../src/resources/room_stream.hpp) | Streaming and resource validation; real-device transition timing |
| Audio | [music_stream.hpp](../src/audio/music_stream.hpp) | Audio format tests and physical playback |
| Persistent data | [profile_store.hpp](../src/storage/profile_store.hpp), [settings.hpp](../src/storage/settings.hpp) | Save safety and recovery tests |

## Example: improve an accessibility mapping

1. Reproduce the existing behavior with a host test. Keep the four saved physical button indices unchanged unless the format is explicitly versioned.
2. Put pure mapping logic in the input mapping module, not the PSP frame loop.
3. Preserve direction and shoulder input bits. Combine jump aliases before edge detection. In practice sessions, preserve the replay control.
4. Run the focused test:

```sh
cmake -S . -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-host --target input_mapping_tests
ctest --test-dir build-host -R '^input_mapping_equivalence$' --output-on-failure
```

5. Run the wider host suite and native build. For input changes, verify actual PSP controls, pause, remapping and persistence.

## Extension contracts

- Pure gameplay and input logic must not call PSP APIs.
- Native rendering owns GE submission, synchronization and texture residency. Do not reuse buffers before synchronization.
- Resource workers own only their pending buffers; publication is coordinated by the game thread.
- Save changes preserve alternating records, checksums and recovery behavior.
- No new allocations or unbounded work in the frame loop. Measure before optimizing.

See [architecture](ARCHITECTURE.md), [formats](FORMATS.md) and [coding style](STYLE.md).
