# PluginKit

C++20 development tools and editor components for independent audio plug-ins. JUCE 8 and 9 projects supply their own framework. CMake 3.22 or later is required. The core suite has no framework dependency.

## Integration

Add PluginKit once, commit the gitlink, then clone consumers recursively.

```sh
git submodule add https://github.com/silvansky/PluginKit.git libs/PluginKit
git submodule update --init --recursive
```

After declaring a JUCE shared-code target named Echo, select the helpers you need.

```cmake
include(libs/PluginKit/cmake/PluginKit.cmake)
kit_build_date(Echo)       # expects cmake/BuildDate.h.in with @BUILD_DATE@
kit_shot(Echo)             # tools/Screenshot.cpp
kit_tests(Echo)            # tests/ContractTests.cpp and tests/parameters.txt
kit_au(Echo)               # optional local tools/AUSmoke.cpp for custom assertions
kit_presets(Echo ECHO)     # optional presets/*.xml, ECHO_PRESET_DIR, ECHO_PRESET_AUTHORING
```

The shot entry point is a small adapter.

```cpp
#include "PluginProcessor.h"
#include "tools/Shot.h"
int main(int argc, char** argv) { return kit::shot<EchoProcessor>(argc, argv); }
```

Build EchoShot explicitly. Multi-config generators put it under the configuration directory.

```sh
cmake --build build --config Release --target EchoShot
build/EchoShot --list
build/EchoShot --out build/editor.png --scale 2 --layout stereo --audio 250 --settle 400
```

Use repeated `--param id=value` in plain units, choice indices, `--preset "Name"` on supported processors, `--hover x,y` in editor coordinates and `--input noise` or a mono/stereo WAV. Audio defaults to silence at 48 kHz. WAV input sets the sample rate. The default block is 512 samples with an exact final partial block. Layout accepts mono, stereo or input:output[:sidechain] channel counts. Config can opt into positional Dist commands and an editor-specific `--scene`. The timer pump uses Core Foundation on macOS and the Windows message queue on Windows. Run `EchoShot --check-timers` alone to require two real JUCE timer ticks and one posted update without forcing callbacks synchronously.

## Tests

See [AGENTS.md](AGENTS.md) for standalone verification. The consumer contract executable calls `kit::tests<Processor>(argc, argv, scenario)`. Running it without arguments prints a reviewable parameter schema. Commit the reviewed result as tests/parameters.txt. CTest supplies the reference path. Parameter order, IDs, versions, bounds, intervals, defaults and choice mappings must match exactly. The three automation probes allow rounding to three decimal places and, for continuous ranges, a relative tolerance of four float epsilons. Differences appear in the CTest log. Tests exercise full and partial APVTS XML sessions in fresh instances, corrupt and unrelated data, transport, rates and layouts. At each rate and supported layout, the variable block sequence rotates through silence, impulse, constant, sine and seeded noise so each size sees every input. `kit::measureHeap` counts ordinary and aligned C++ new/delete (including arrays) on the calling thread. On macOS CMake links KitDarwinHeap only into the tests. It also counts calls to malloc, calloc, realloc and free routed through dyld. A single operation may register at both layers. The probe tests itself before exercising the first and later blocks. Private allocators, locked operations, file access, other threads and callback deadlines require separate tests.

`scripts/check.py` checks the test inventory, runs CTest, then verifies native timer delivery, renders and error paths. On macOS it also inspects the three Release bundles for trace symbols and accidental test library dependencies. Pass the plugin name, required test names, optional design size and repeated scenarios. macOS requires the AU test. Code 77 means the system audio component service was unavailable. The AU test loads the specified bundle without installation. The separate install script takes the built component path and defaults to user scope. It backs up an existing component and runs auval. System installation requires --system.

For projects using the shared widgets, include `testing/Widgets.h` in the contract test and call `kit::widgetTests(state, id)` with a continuous linear 0..1 parameter. The probe synthesizes slider events and checks the host gesture count, typed percentages, reset, host feedback and inherited help without opening a desktop window.

### Trace integration tests

The default build has no JUCE dependency. With a local JUCE checkout, configure
a separate directory for each configuration. Repeat with Release to verify that
the trace is compiled out. Both builds also test an explicit `KIT_DISABLE_TRACE`.

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug -DKIT_JUCE_SOURCE_DIR=/path/to/JUCE
cmake --build build-debug --config Debug
ctest --test-dir build-debug -C Debug --output-on-failure --no-tests=error
```

## Optional modules

- Compile ui/LookAndFeel.cpp and ui/Widgets.cpp together for the sui palette, fonts, accent inheritance, switches, editable values and sliders. Canvas.h keeps design coordinates fixed while the editor scales. Call `ValueField::setNumericInput("%")` for a percentage mapped to a fraction. The other units are `s` (also accepts ms), `x`, `dB` and an empty string. Bare values use the display unit. Invalid input leaves the setting and automation untouched. Unattached fields can pass a setter as the second argument.
- Presets use the APVTS root, a plugin name and presetVersion 1. Bind a child after initializing defaults to refresh plugin-specific snapshots on recall. The LEGACY argument enables old unversioned trees for consumers with that history. Reconfigure CMake after changing the XML bank. Host programs use only embedded entries. Authoring is available in Debug, Release Standalone, and explicitly opted-in Release plugins.
- diagnostics/Trace.h provides KIT_TRACE_MEMBER and KIT_TRACE_BLOCK for Debug. Set KIT_DISABLE_TRACE consistently across all translation units to opt out. Each instance has one audio producer and one message-thread consumer.

## License and origins

Copyright (c) 2026 Valentine Silvansky. [MIT](LICENSE). Preset support and build helpers derive from VarispeedDelay under its MIT option. The AU loader, installer and hover handling derive from the Dist projects. The sui components originated in FormantSweep and SweepEQ. Frameworks and linked products retain their own licenses. PluginKit includes no framework sources.
