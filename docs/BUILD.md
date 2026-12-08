# Build from source

## Requirements

- Linux or WSL, CMake 3.20 or later, Ninja and a C++17 compiler.
- PSPDEV/PSPSDK for native PSP compilation.
- Python 3.11 or later for offline tools; some importers require Pillow.
- Legitimately sourced Main Babe runtime data for a playable installation.

## PSP

From the repository root with PSPDEV on PATH:

```sh
psp-cmake -S . -B build-psp -G Ninja -DCMAKE_BUILD_TYPE=Release -DJK_DEV_TOOLS=OFF -DJK_EMBED_DEMO=OFF
cmake --build build-psp --target JumpKinglet --parallel
python3 tools/pbp_info.py build-psp/game/EBOOT.PBP --expect-title JumpKinglet --expect-release 1.0.0
```

The output is build-psp/game/EBOOT.PBP. It is the engine, not a complete copy of the campaign.

## Host

```sh
cmake -S . -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-host --parallel
ctest --test-dir build-host --output-on-failure --no-tests=error -E '^authorized_campaign_07$'
```

The excluded test requires separate authorized fixture data. See [testing](TESTING.md).

## Packaging

Prepare authorized local resources using the [resource pipeline](ASSETS.md). Use the engine packaging tool after verifying the native build:

```sh
python3 tools/package_psp.py build-psp/game/EBOOT.PBP JumpKinglet-1.0.0-PSP-Engine.zip
```

Keep original game content and private evidence outside distribution packages. Check the license and rights before publication.
