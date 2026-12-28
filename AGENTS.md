# PluginKit

Read README.md before editing. PluginKit is a public MIT repository. Keep changes portable between independent JUCE 8 and 9 consumers. Never assume a parent workspace, a particular checkout name, or a sibling dependency. Do not vendor JUCE, SDKs, artwork, plug-in DSP, user data or factory banks.

## Boundaries

- Keep signal generation and the single-producer event queue independent of JUCE. Keep processor integration, UI, AU, preset and CLI support opt-in. The consumer supplies its framework and owns layout policy, gestures, DSP, parameter IDs and migration.
- Keep CMake functions relative to CMAKE_CURRENT_FUNCTION_LIST_DIR. Avoid a second compilation of JUCE in a test executable. Link Allocation.cpp and the macOS heap probe exclusively in test binaries via kit_test_heap. Preserve the positive controls under optimisation.
- Allocate before audio starts. The producer may only publish bounded POD events. Drain on the message thread. Guard every trace call in Release and exercise overflow and throttling.
- Program indices cover embedded data only. Preserve legacy preset names and order. Validate the entire input before changing values. Keep user file access out of host program loads. Test missing fields and rejected state separately.
- Keep the original positional Dist CLI and named Shot options. Validate all paths and values, use native event dispatch, and render without a desktop peer. Test both valid and invalid WAV paths.
- Preserve copyright notices and record source provenance in README.md.

## Verification

Run the standalone suite in this directory.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure --no-tests=error
bash -n scripts/install-au.sh
python3 scripts/check.py --help
```

For trace changes, supply a local JUCE checkout with `-DKIT_JUCE_SOURCE_DIR=/path/to/JUCE`.
Build and run CTest in both Debug and Release. The optional tests exercise a worker thread,
queue overflow, throttling, message-thread delivery and the explicit opt-out.

For changes using JUCE, build at least one consumer for each affected JUCE major. Run the exact check.py invocation from each consumer workflow. Inspect PNGs and compare at the same OS, font and scale. For a CLI migration, exercise legacy commands too. Report compiler warnings, skipped audio services and untested platforms. Installation, publishing and tag creation require an explicit request.

Commit shared changes here first. Pin each consumer to a published commit with its own submodule update. Do not advance unrelated consumers or track a branch at configure time.
