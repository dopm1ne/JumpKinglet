# Tests

Host regression coverage is organized around simulation, campaign state, input, animation, dialogue, menus, HUD, resource validation, audio, storage, and streaming. Use authored fixtures for deterministic checks. Tests that require separately authorized resources must be identified explicitly.

See [testing](../docs/TESTING.md) for build and execution commands, exclusions and native-device validation. Preserve test coverage when refactoring; do not replace measured failures with weaker assertions.
