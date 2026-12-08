# Installation and troubleshooting

Download the complete PSP archive from [JumpKinglet-1.0.0-PSP.zip](https://github.com/dopm1ne/JumpKinglet/releases/download/v1.0.0/JumpKinglet-1.0.0-PSP.zip). Extract it to the Memory Stick root. All runtime resources are included. The separate engine-only build is intended for development.

## Memory Stick layout

```text
PSP/
  GAME/
    JumpKinglet/
      EBOOT.PBP
      data/
```

Launch it from Game > Memory Stick. Do not add diagnostic markers, source code or host-side scripts to the game directory.

## Updating

Back up the entire existing game folder, particularly saves and settings. Prepare the replacement in a separate directory, verify its executable and required resources, and retain the previous working copy until the updated installation is verified. Do not overwrite saves blindly.

## Troubleshooting

- Game not shown: check the folder layout and EBOOT.PBP.
- Missing resources: verify the authorized runtime data is present and compatible with the executable.
- Save or storage problems: preserve the existing files, including any .damaged archives; do not repeatedly overwrite a damaged installation.
- Unexpected behavior: record the console model, game version, steps to reproduce and whether the issue also occurs in PPSSPP.

See [build instructions](BUILD.md) for source compilation and [third-party notices](../THIRD_PARTY_NOTICES.md) for resource rights.
