# RevRev: spec

For Thomas · Version 5, 22 December 2026 · called Dice FX until version 0.5

Version 1 was a four-effect dice-roll plugin. bisu narrowed it to one effect on 22 December. The old text is in the Git history.

## Goal
One thing done well: a reverse delay for Ableton Live that is quick to dial in and fun to play.

## Stack
C++ with JUCE and CMake. VST3 and Standalone, plus AU on macOS. Check the JUCE license terms before release.

## Look
bisu chose this on 22 December: a chain of white vertical blocks, one per module, in the order the sound passes through them. Each slider is a cat paw that you raise and lower. The cat is a white ragdoll, so everything is white, pink and grey, with blue eyes.

## Controls
| Block, left to right | Range |
|---|---|
| Time | 1/32, 1/16, 1/8, 1/8 dotted, 1/4, 1/2, 1 bar |
| Pitch | -12 to +12 semitones |
| Feedback | 0 to 85% |
| Drive | 0 to 100%, saturation into distortion |
| Reverb | 0 to 100% |
| Dry/Wet | 0 to 100% |

| In every block | What it does |
|---|---|
| On/off, next to the name | One click. Off turns the module grey and keeps its settings |
| Paw | Drag it, or press anywhere in its lane to bring it there |
| Pattern | One of 15 shapes, one bar long. Steady leaves the paw's value alone |

The top bar has 2 factory presets, Halo (drum loops) and Undertow (pads), plus your own through "Save current". The order of the blocks is fixed.

All controls, patterns and switches can be automated. The window is 16:9 and resizable. Double-click a control to reset it.

## Sound
Signal order: **Reverse with pitch → Repeats → Drive → Reverb → Dry/Wet → Safety**. [REVERSE_DELAY.md](REVERSE_DELAY.md) explains each part.

- Slices follow Live's tempo and beat grid. Without a host tempo, it runs at 120 BPM.
- All repeats stay reversed.
- At very slow tempos, a slice longer than 6 seconds is halved so it stays on the beat.

**On/off:** click the power button, the name or the value. Off means:

| Module | When it's off |
|---|---|
| Dry/Wet | You hear only your dry sound |
| Time | Slices play forwards, like a normal delay with the same time. Its pattern rests |
| Pitch | Original pitch, at once |
| Feedback, Drive, Reverb | The same as 0% |

**Menus:** presets and patterns have a ‹ and › at the ends to step through the options, round and round. A click anywhere else opens the full list.

## Patterns
Inspired by Cableguys ShaperBox: a curve, locked to the song, moves each control. The paw sets the peak and the pattern moves it below that.

| Module | What a pattern does |
|---|---|
| Dry/Wet | Opens and closes the effect. Your dry sound fills the gaps |
| Time | High keeps the full slice, the middle halves it, low cuts it to a quarter (never below 1/32). Stays on the grid |
| Pitch | Moves between the original pitch and the paw, with tape-style glides. Does nothing while the paw is at 0 |
| Feedback | Moves the repeats up and down |
| Drive | Moves the distortion up and down |
| Reverb | Opens and closes the way into the room. Tails ring on |

Shapes: Steady, Pulse, Offbeat, Pump, Pluck, Rise, Fall, Wave, Ripple, Stutter, Tresillo, Clave, Stairs, Build, Broken.

- Corners are rounded over a few milliseconds, so steps don't click.
- A bar is always four beats, so in other time signatures the patterns drift against the bar.
- Sets and presets saved before patterns existed open with every pattern on Steady and every module on.
- Sets and presets saved under the name Dice FX open too.

## Rules
- At 0% Dry/Wet, input below -2 dBFS passes through unchanged. The plugin adds no latency.
- Output never exceeds -1 dBFS.
- An invalid value (NaN or infinity) mutes the output, then it recovers.
- No memory allocation, locks or file access on the audio thread.

## Done when
- The build passes pluginval at strictness 5 or higher.
- Tests pass at 44.1, 48 and 96 kHz, with buffers from 32 to 2048 samples.
- 200 rapid preset changes cause no crashes, invalid samples or runaway feedback.
- Thomas has tried a drum loop, a vocal and a pad, and every factory preset is approved by ear.

## Not in this version
Dice rolls and locks, the other effects from version 1, drawing or importing patterns and the custom-sequenced chain (see [vnext](BUILD_PLAN.md#vnext-dont-build-yet)), pattern lengths other than one bar, free (unsynced) time, crossfade control, ducking.
