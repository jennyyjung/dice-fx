# Dice FX: spec

For Thomas · Version 2, 22 December 2026 · "Dice FX" is a working name

Version 1 was a four-effect dice-roll plugin. bisu narrowed it to one effect on 22 December. The old text is in the Git history.

## Goal
One thing done well: a reverse delay for Ableton Live that is quick to dial in and fun to play.

## Stack
C++ with JUCE and CMake. VST3 and Standalone, plus AU on macOS. Check the JUCE license terms before release.

## Controls
| Place | Control | Range |
|---|---|---|
| Middle (the die) | Dry/Wet | 0 to 100% |
| Top left | Time | 1/32, 1/16, 1/8, 1/8 dotted, 1/4, 1/2, 1 bar |
| Bottom left | Pitch | -12 to +12 semitones |
| Top right | Drive | 0 to 100%, saturation into distortion |
| Bottom right | Reverb | 0 to 100% |
| Under the die | Feedback | 0 to 85% |
| Top bar | Presets | 10 placeholders with random values, plus your own through "Save current" |

All six controls can be automated. The window is 16:9 and resizable. Double-click a control to reset it.

## Sound
Signal order: **Reverse with pitch → Repeats → Drive → Reverb → Dry/Wet → Safety**. [REVERSE_DELAY.md](REVERSE_DELAY.md) explains each part.

- Slices follow Live's tempo and beat grid. Without a host tempo, it runs at 120 BPM.
- All repeats stay reversed.
- At very slow tempos, a slice longer than 6 seconds is halved so it stays on the beat.

## Rules
- At 0% Dry/Wet, input below -2 dBFS passes through unchanged. The plugin adds no latency.
- Output never exceeds -1 dBFS.
- An invalid value (NaN or infinity) mutes the output, then it recovers.
- No memory allocation, locks or file access on the audio thread.

## Done when
- The build passes pluginval at strictness 5 or higher.
- Tests pass at 44.1, 48 and 96 kHz, with buffers from 32 to 2048 samples.
- 200 rapid preset changes cause no crashes, invalid samples or runaway feedback.
- Thomas has tried a drum loop, a vocal and a pad, and the ten placeholders are replaced with tuned presets.

## Not in this version
Dice rolls and locks, the other effects from version 1, free (unsynced) time, crossfade control, ducking.
