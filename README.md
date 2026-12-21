# Dice FX

A playful multi-effect for Ableton Live: load it, roll the dice, keep the happy accidents.

**Status:** milestone 1 of 4. Audio passes through unchanged. The knobs and lever move and can be automated; the die and presets come later.

- [Spec](docs/SPEC.md)
- [Build plan](docs/BUILD_PLAN.md)
- [Safety review](docs/SAFETY_REVIEW.md)
- [Installing on Windows](docs/INSTALL-WINDOWS.txt)

## Build

Needs CMake 3.22 or later and a C++20 compiler. CMake downloads JUCE and Catch2.

```
cmake -S . -B build
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The VST3 and the Standalone test player end up in `build/DiceFX_artefacts/Release`.

GitHub Actions builds, tests and validates a Windows version on every push. Download it from the run's **DiceFX-Windows** artifact.

Never enable fast-math: it removes the NaN checks that protect the output.
