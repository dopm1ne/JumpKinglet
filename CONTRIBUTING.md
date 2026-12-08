# Contributing to JumpKinglet

Small, useful changes are welcome: bug reports, documentation, accessibility, tests and native PSP improvements.

## Start in five steps

1. Read the [module map](docs/EXTENDING.md) and [build guide](docs/BUILD.md).
2. Fork the repository.
3. Create a focused branch, for example `git switch -c fix/menu-navigation`.
4. Make the change and run the relevant tests before and after it.
5. Open a pull request explaining the problem, solution, evidence and any limitations.

## Quick local check

```sh
cmake -S . -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-host --parallel
ctest --test-dir build-host --output-on-failure -E '^authorized_campaign_07$'
```

The excluded test needs separately authorized local fixtures; record that exclusion. See [testing](docs/TESTING.md) for native PSP validation.

## Where to change things

| Want to improve | Start here |
| --- | --- |
| Movement or collision | [src/core](src/core/) |
| Button mapping | [input_mapping.hpp](src/core/input_mapping.hpp) |
| Menu or HUD | [src/render](src/render/) |
| Audio | [src/audio](src/audio/) |
| Resource loading | [src/resources](src/resources/) |
| Saves or settings | [src/storage](src/storage/) |
| Documentation or translation | [docs](docs/) |

Use the [extension guide](docs/EXTENDING.md) for a concrete example and the [coding style](docs/STYLE.md) for naming, formatting and hardware constraints.

## Keep contributions safe

- Keep formatting-only changes separate from behavior changes.
- Preserve save and resource layouts, simulation timing and GU ordering.
- Never include commercial game files, extracted assets, personal saves, credentials or code you cannot license.
- Include reproducible evidence for performance claims and identify the tested hardware.
- Disclose copied or generated code and its provenance when material to the contribution.

Write the pull request in English when possible. Submit only material you have the right to contribute under the project's [MIT License](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md).
