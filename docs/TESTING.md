# Testing

Host regression tests exercise gameplay, resource parsing, audio formats, menu layout, rendering policies, storage recovery and other deterministic contracts. They do not measure real-console performance.

## Host tests

```sh
cmake -S . -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-host --parallel
ctest --test-dir build-host --output-on-failure -E '^authorized_campaign_07$'
python3 -m unittest discover -s tools -p 'test_*.py'
```

Run the separately provisioned authorized campaign fixture test when its inputs are available. Record skipped tests rather than treating them as passed.

## Author credit regression

The host test `author_credit_identity` checks the displayed credit, character count and stable storage. It requires no PSP or game assets.

## Focused input mapping regression

```sh
cmake --build build-host --target input_mapping_tests
ctest --test-dir build-host -R '^input_mapping_equivalence$' --output-on-failure
```

The pure C++ test compares all 24 valid button permutations, 16 face-button combinations and 16 flag combinations against the reference mapping (6,144 cases). It checks preservation of non-face input and both dual-button presets. The test does not exercise the PSP hardware or storage.

## Native build and device validation

Build with JK_DEV_TOOLS disabled for normal play and enabled only for isolated diagnostic work. Verify the PBP identity and exact hash. Test on the intended physical PSP models: normal movement, scene changes, audio, pause, save/exit/continue and campaign completion. Keep test saves separate.

Record model, clock, settings, build and resource fingerprints, measured frame timing and test scope. A successful compilation, emulator run or screenshot is not hardware certification. See [build](BUILD.md).
