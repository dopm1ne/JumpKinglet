# Coding style and review

Keep code easy to read before trying to make it clever. Use C++17, explicit ownership and descriptive names. Use the repository's .clang-format configuration for C++ files.

## Formatting

With Clang-Format installed:

```sh
clang-format -i src/core/input_mapping.hpp tests/input_mapping_tests.cpp
clang-format --dry-run --Werror src/core/input_mapping.hpp tests/input_mapping_tests.cpp
```

Format only the files relevant to the change. Keep formatting in its own commit if the diff would otherwise obscure behavior. Review private include fragments in their surrounding translation-unit context.

## Naming and interfaces

- Prefer descriptive names, such as drawEndingCredits, over milestone-number suffixes.
- Name units and binary masks; preserve serialized values, filenames and ABI identifiers unless an explicit compatibility migration is designed.
- Give each function one responsibility. Extract testable pure logic where possible.
- Include direct dependencies, use bounded data and avoid implicit ownership.
- Document hardware constraints (GE synchronization, DMA alignment, cache ownership) and why they exist. Avoid comments that merely restate syntax.

## Verification order

Record the baseline, run the focused regression before and after the change, then run the full host suite and native build. Test physical PSP behavior for changes involving rendering, timing, audio, memory or persistence. Do not report a skipped test as passed. Do not infer speed improvements from a readability-only change.
