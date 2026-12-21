# Dice FX: starter plugin spec

For Thomas · Draft, 21 December 2026 · "Dice FX" is a working name

## Goal
A fast, playful multi-effect for Ableton Live: load it, roll the dice, keep the happy accidents.

## Stack
C++ with JUCE and CMake. Build VST3 (plus AU on macOS) and a Standalone app with file playback and looping for testing. Check the current JUCE license terms before release.

## UI (one fixed window, 16:9, resizable)
- **Top:** preset dropdown with 8 factory presets and "Save current".
- **Corners:** Knob 1 top left, Knob 2 bottom left, Knob 3 top right, Knob 4 bottom right.
- **Center:** large die. Click to roll.
- **Below the die:** lever from SAFE (left) to WEIRD (right). It sets how far a roll can go.
- **Right-click a knob:** lock it (show a padlock). Locked sections never change on a roll.

## Parameters and DSP
Signal order: **Stutter → Grit → Filter → Space → safety limiter**. A knob at 0 bypasses its section.

| Control | Knob does | Die picks (hidden) |
|---|---|---|
| 1 Stutter | Wet amount | Rate 1/4 to 1/32, repeat length, reverse chance |
| 2 Filter | Intensity | Low-, band- or high-pass, resonance, tempo-synced movement |
| 3 Grit | Drive | Saturation or bitcrush blend, tone |
| 4 Space | Send | Delay or reverb, time, feedback |

The host sees 5 automatable parameters: 4 knobs and Weirdness (all 0 to 1).

## Roll behavior
- A roll sets new knob positions and hidden values for unlocked sections.
- **Safe:** knobs 0 to 0.5, slower rates, feedback up to 35%, no reverse.
- **Weird:** knobs 0 to 1, all rates, feedback up to 85%, frequent reverse.
- Interpolate between these as the lever moves.
- Smooth changes to avoid clicks, and apply new stutter settings on the next beat.
- Save all values, locks and hidden settings in the Live set and in presets, so a reopened project sounds the same.

## Rules
- No memory allocation, locks or file access on the audio thread.
- Follow host tempo and transport. Use 120 BPM if none is available.
- Output never exceeds -1 dBFS.

## Level safety
- **Grit:** gain-compensate the output, so more drive doesn't mean louder.
- **Filter:** compensate for resonance boosts, or soft-clip after the filter.
- **Space:** cap feedback below 100%, soft-saturate inside the loop and add a DC blocker.
- **Stutter:** crossfade the repeat edges, so there are no clicks or level jumps.
- **End of chain:** a fast soft clipper for stray peaks, a limiter for sustained overs, and a guard that mutes the output on NaN or infinity. Transparent on normal sounds: a seatbelt, not part of the sound.

## Build order (each step must run before the next)
1. Passthrough plugin with the UI that loads in Ableton.
2. Four effects with manual knobs.
3. Die, lever and locks.
4. Presets and state recall.

## Done when
- The build passes pluginval at strictness 5 or higher.
- With all knobs at 0 and input below the limiter threshold, output matches input (after latency compensation).
- Tests pass at 44.1, 48 and 96 kHz, with buffers from 32 to 2048 samples.
- 200 rapid rolls cause no crashes, invalid samples or runaway feedback.

## Live testing
After each step, the agent builds, runs the tests, sends Thomas a Windows VST3 and lists what to check. Thomas installs it, rescans plugins in Ableton, tries a drum loop, vocal and pad, and reports clicks, level jumps and dull rolls.

## Not in version 1
Drawable curves, multiband, tape stop, pitch and formant, reverse reverb.
