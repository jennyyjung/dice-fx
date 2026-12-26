# RevRev: spec

For Thomas · Version 7, 26 December 2026 · called Dice FX until version 0.5

Version 1 was a four-effect dice-roll plugin. bisu narrowed it to one effect on 22 December. The old text is in the Git history.

## Goal
One thing done well: a reverse delay for Ableton Live that is quick to dial in and fun to play.

## Stack
C++ with JUCE and CMake. VST3 and Standalone, plus AU on macOS. Check the JUCE license terms before release.

## Look
bisu chose this on 22 December: a chain of white vertical blocks, one per module, in the order the sound passes through them. Each slider is a cat paw that you raise and lower. The cat is a white ragdoll, with grey fur and blue eyes. On 24 December bisu replaced every pink with blue and asked for clouds floating at the top: the background, inner ears, cheeks, nose and paw pads are soft blues, the greys are unchanged, and whatever is lit, playing or under the mouse is a stronger blue.

## Controls
| Block, in the standard order | Range |
|---|---|
| Time | 1/32, 1/16, 1/8, 1/8 dotted, 1/4, 1/2, 1 bar |
| Pitch | -12 to +12 semitones |
| Feedback | 0 to 85% |
| Drive | 0 to 100%, saturation into distortion |
| Reverb | 0 to 100% |
| Dry/Wet | 0 to 100% |

| In every block | What it does |
|---|---|
| On/off, next to the name (not on Dry/Wet) | One click. Off turns the module grey and keeps its settings |
| Solo | Right-click anywhere on a module to switch all the others off. Right-click it again to bring them back. Dry/Wet can't be soloed, and stays as it is |
| Paw | Drag it, or press anywhere in its lane to bring it there |
| Move (not Dry/Wet) | Drag a module by its name, value or edge. See [Moving modules](#moving-modules) |
| Pattern | One of 15 shapes, one bar long. Steady leaves the paw's value alone |

The top bar has Init and 10 factory presets, plus your own through "Save current". A new RevRev starts at Init: Time at 1/4, everything else at 0, every module on and every pattern on Steady. With Dry/Wet at 0 the track passes through untouched. Halo (drum loops) and Undertow (pads) are approved by ear. bisu asked for 8 placeholders that combine them in other ways: Sunbeam, Moonwell, Paper Kite, Deep End, Fifth Cloud, Slow Tide, Skylark and Cat Nap. A factory preset puts the modules back in the standard order. Your own presets keep the order they were saved with.

All controls, patterns, switches and the order can be automated. The window is resizable and keeps its shape. Double-click a control to reset it to Init.

## Sound
Standard order: **Reverse with pitch → Repeats → Drive → Reverb → Dry/Wet → Safety**. [REVERSE_DELAY.md](REVERSE_DELAY.md) explains each part.

- Slices follow Live's tempo and beat grid. Without a host tempo, it runs at 120 BPM.
- All repeats stay reversed.
- At very slow tempos, a slice longer than 6 seconds is halved so it stays on the beat.

**On/off:** click the power button, the name or the value. Dry/Wet has no switch, because its paw at 0% does the same. Off means:

| Module | When it's off |
|---|---|
| Time | Nothing is reversed. The track plays straight through the other modules after a predelay of 1/32, and Feedback's echoes come every 1/4. The paw and its pattern change nothing |
| Pitch | Original pitch, at once |
| Feedback, Drive, Reverb | The same as 0% |

**Menus:** presets and patterns have a ‹ and › at the ends to step through the options, round and round. A click anywhere else opens the full list.

## Moving modules
bisu asked for this on 26 December. The sound passes through the modules from left to right, so moving one changes the sound. Dry/Wet stays at the far right.

**Dragging** follows common patterns for sortable lists, such as [dnd-kit](https://mintlify.com/clauderic/dnd-kit/guides/animations) and [react-beautiful-dnd](https://medium.com/@alexandereardon/beautiful-interactions-8f67502ccf73), and the module chain in [iZotope RX](https://s3.amazonaws.com/izotopedownloads/docs/rx8/en/module-chain/index.html):

- The dots at the top show what can be dragged. A click still switches the module on or off.
- The held module rises and stays exactly under the mouse. It only moves sideways, and stops at the first and the last place.
- The others glide aside once it is halfway over them, in about a quarter of a second. They can change direction on the way, and you can pick up the next module without waiting.
- A darker place shows where it will land. The sound changes when you let go, with a dip of 20 ms in the effect so that nothing clicks. The dry sound carries on.

**What each module does in another place:**

| Module | In another place |
|---|---|
| Time | Reverses whatever comes before it. **Reverb before Time** turns the reverb tail around too |
| Pitch | Right after Time, it changes the speed of the slices, like tape. Anywhere else it is a pitch shifter that works in pieces of 1/32, which sounds grainier. Going up, it can be late by 1/32 plus 40 ms at +12 |
| Feedback | Echoes whatever comes before it. Modules after it treat all the echoes together. It isn't a loop around the other modules |
| Drive | Distorts whatever comes before it. **Drive before Reverb** is a clean room around a dirty sound, the other way round distorts the room |
| Reverb | Adds a room to whatever comes before it |

Some swaps barely change the sound while the patterns are on Steady: Time with Drive, Time with Feedback, and Feedback with Reverb. A module at 0% also makes no difference wherever it is.

The order is saved in Live sets and in your presets, and a bounce follows it. Sets and presets from before version 0.9 open in the standard order, which sounds exactly as it did.

## Bounce a reverse reverb
bisu asked for this on 24 December. A live effect can't hear the future, so its swells come after the sound. A bounce can put them before it. Two rows sit below the modules and share one time axis.

| Row | What it does |
|---|---|
| **Original** | Drop an audio file anywhere on the window, press **Open file**, or press **Catch** to record what plays through the track. Up to 60 seconds |
| **Reverse** | Shows the reverse reverb of that sound, and marks where the original starts. **Preview** plays it instead of the track, as **Reverse** alone or **Both** together with the original. Drag the waveform into your DAW to get it as a WAV |

- **How it's made:** the sound is turned around, played through the modules and turned around again. Every swell and echo then leads into its sound.
- **It follows the modules:** move a paw, change a pattern or change the tempo, and it is made again.
- **Dry/Wet:** a bounce is always the effect alone, so this paw does nothing here. Its pattern still shapes the bounce.
- **On the grid:** the file starts 1 to 4 whole bars before the original, and lasts a whole number of bars. Put its start that many bars before your sound.
- **Files a DAW has just made**, such as a clip consolidated in Live, may not be finished on disk. RevRev reads what is there, and keeps trying for about 3 seconds.
- **Splice:** drag a downloaded sample from the Splice app. Splice sounds in Live's own browser can't be dropped on any plugin, [a limit of Live](https://help.ableton.com/hc/en-us/articles/22060471916316-Splice-integration-in-Ableton-Live-FAQ). Put those on the track and use Catch.
- **Catch** starts at the first sound. If the song is already sounding, it waits for the next bar. It ends when you press Stop, when the song stops, or after 60 seconds.
- **Files** are kept in `Music/RevRev Bounces`, because Live sets refer to them there. RevRev never deletes them.
- The sound in the Original row isn't saved in the Live set.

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
- The audio thread never allocates memory, waits for a lock or touches a file.

## Done when
- The build passes pluginval at strictness 5 or higher.
- Tests pass at 44.1, 48 and 96 kHz, with buffers from 32 to 2048 samples.
- 200 rapid preset changes cause no crashes, invalid samples or runaway feedback.
- Thomas has tried a drum loop, a vocal and a pad, and every factory preset is approved by ear.

## Not in this version
Dice rolls and locks, the other effects from version 1, drawing or importing patterns (see [vnext](BUILD_PLAN.md#vnext-dont-build-yet)), pattern lengths other than one bar, free (unsynced) time, crossfade control, ducking.
