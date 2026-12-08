# Native engine

The C++17 runtime is organized by responsibility:

- [audio/](audio/): decoding, buffering and music streaming.
- [core/](core/): deterministic movement, collision and terrain.
- [game/](game/): campaign, sessions, animation, dialogue and PSP entry point.
- [render/](render/): GU rendering, texture residency, UI and presentation.
- [resources/](resources/): validated packs and room streaming.
- [storage/](storage/): persistent settings and save recovery.
- [platform/](platform/): PSP services, I/O and workers.
- [diagnostics/](diagnostics/): isolated verification and measurement.

See [architecture](../docs/ARCHITECTURE.md) for ownership and runtime contracts. Internal binary identifiers are part of the compatibility contract.
