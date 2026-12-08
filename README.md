<h1 align="center">JumpKinglet</h1>

<p align="center"><strong>Jump King, reimplemented natively for PlayStation Portable.</strong></p>

<p align="center">
  <img alt="Version 1.0.0" src="https://img.shields.io/badge/version-1.0.0-445A83?style=flat-square">
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&amp;logo=cplusplus&amp;logoColor=white">
  <img alt="PSP" src="https://img.shields.io/badge/platform-PSP-30343B?style=flat-square&amp;logo=playstation&amp;logoColor=white">
  <a href="LICENSE"><img alt="MIT License" src="https://img.shields.io/badge/license-MIT-467C66?style=flat-square"></a>
  <img alt="PSPSDK" src="https://img.shields.io/badge/SDK-PSPSDK-30343B?style=flat-square">
</p>

<p align="center">
  <a href="https://github.com/dopm1ne/JumpKinglet/releases/download/v1.0.0/JumpKinglet-1.0.0-PSP.zip"><img alt="Download JumpKinglet 1.0.0 for PSP" src="https://img.shields.io/badge/Download-JumpKinglet%201.0.0-238636?style=for-the-badge&amp;logo=playstation&amp;logoColor=white"></a>
</p>
<p align="center">Complete PSP package · 62.9 MB · Extract and play<br>
  <a href="https://github.com/dopm1ne/JumpKinglet/releases/tag/v1.0.0">Release notes</a> · <a href="https://github.com/dopm1ne/JumpKinglet/releases/download/v1.0.0/JumpKinglet-1.0.0-PSP.zip.sha256">SHA-256</a>
</p>

<p align="center">
  <a href="https://github.com/dopm1ne/JumpKinglet/releases">Releases</a> ·
  <a href="#screenshots">Screenshots</a> ·
  <a href="#installation">Installation</a> ·
  <a href="#controls">Controls</a> ·
  <a href="docs/README.md">Documentation</a> ·
  <a href="docs/README.es.md">Español</a>
</p>

JumpKinglet brings the Main Babe campaign to PSP through an independent C++17 engine built around the console's native graphics hardware, precise platforming and offline play.

## Screenshots

| | |
| :---: | :---: |
| ![Title screen](docs/screenshots/title.png) | ![Main menu](docs/screenshots/main-menu.png) |
| Title screen | Main menu |
| ![Gameplay](docs/screenshots/gameplay.png) | ![Jump](docs/screenshots/jump.png) |
| Gameplay | Jump |
| ![Pause menu](docs/screenshots/pause-en.png) | ![Controls](docs/screenshots/controls.png) |
| Pause menu | Controls |

Native 480 × 272 screenshots captured in PPSSPP from the final 1.0.0 executable.

[Full gallery](docs/screenshots/README.md).

## Features

- **Main Babe:** 43 screens, charged jumps, special surfaces, NPCs, inventory and campaign ending.
- **Native rendering:** PSPSDK and GU, 480 × 272 output with the original 4:3 playfield.
- **Offline play:** automatic saving, Continue and persistent settings.
- **Accessibility:** configurable controls and English and Spanish interface.
- **Optional HUD:** timer, progress, frame rate and battery indicators.
- **Efficient resource management:** bounded room streaming, indexed textures and buffered audio.

## Compatibility and performance

| Platform | Status |
| --- | --- |
| PSP-3000 | Tested on real hardware |
| PSP-2000 | Tested on real hardware |
| PSP-1000 | Not certified |
| PPSSPP | Functional testing |
| Campaign | Main Babe |
| CPU target | 222 MHz |
| Frame-rate target | 60 FPS |

[Hardware validation](docs/VALIDATION.md) documents measured results, workloads and limitations. Functional play has been confirmed on PSP-2000 and PSP-3000 by the maintainer. Diagnostic measurements are available for PSP-3000.

## Installation

1. Download **[JumpKinglet-1.0.0-PSP.zip](https://github.com/dopm1ne/JumpKinglet/releases/download/v1.0.0/JumpKinglet-1.0.0-PSP.zip)** from Releases.
2. Back up existing saves and settings if updating.
3. Extract the ZIP to the root of your Memory Stick.
4. Launch JumpKinglet from **Game > Memory Stick**.

The complete PSP archive contains all runtime resources. No additional download, conversion or build is needed.

[Installation and troubleshooting](docs/INSTALLATION.md) · [Build from source](docs/BUILD.md)

## Controls

| Input | Default action |
| --- | --- |
| D-pad Left / Right or L / R | Move |
| Cross (X) | Hold to charge, release to jump |
| Square | Interact / confirm |
| Triangle | Statistics |
| START | Pause / menu |

See [controls and accessibility](docs/CONTROLS.md) for remapping and HUD configuration.

## Development

The engine is written in C++17 using PSPSDK and CMake. Native rendering, simulation, audio, resource handling and persistence are organized by responsibility. Host-side tools handle resource preparation and automated regressions.

[Architecture](docs/ARCHITECTURE.md) · [Build](docs/BUILD.md) · [Testing](docs/TESTING.md) · [Extending the engine](docs/EXTENDING.md) · [Contributing](CONTRIBUTING.md)

## Credits

**PSP reimplementation:** dopm1ne

**Original game:** Jump King — Nexile

JumpKinglet is an unofficial, independent fan project. Original game attribution is preserved; this is not an official Nexile release. Original game materials and third-party components retain their respective rights. See [third-party notices](THIRD_PARTY_NOTICES.md). Independently authored engine code is licensed under the [MIT License](LICENSE); original game content is excluded from the MIT license.
