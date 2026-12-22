# Dice FX

One tempo-synced reverse delay for Ableton Live, built with JUCE. Read `docs/SPEC.md` before changing behavior and `docs/BUILD_PLAN.md` for status.

## Build and test

```
cmake -S . -B build
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

- Test the Release build. It is what ships.
- Every push builds, tests and runs pluginval on Windows, then uploads the **DiceFX-Windows** artifact. Thomas tests on Windows, so his builds come from there.

## Rules

- JUCE with CMake is the required stack. Its version is pinned in `CMakeLists.txt`.
- Never enable fast-math. It removes the NaN checks that protect the output.
- On the audio thread: no memory allocation, locks or file access.
- Output never exceeds -1 dBFS, and NaN or infinity mutes it. The final safety stage is a seatbelt, not part of the sound: fix level problems in the module that causes them.
- The plugin adds no latency. At 0% Dry/Wet, input below -2 dBFS passes through unchanged.
- Never rename or reorder the parameter IDs in `src/Parameters.h`, or change the plugin codes in `CMakeLists.txt`. Saved Live sets depend on them.
- CI runs the first `powershell` block in `README.md` as the install test. Keep it first and working.
- When behavior changes, update `docs/SPEC.md` in the same change.
