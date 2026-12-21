# Dice FX: step-by-step build order (JUCE)

Proposal, revision 2, 21 December 2026. Implements [SPEC.md](SPEC.md) and [SAFETY_REVIEW.md](SAFETY_REVIEW.md). The spec's four build steps stay as the milestones; each is split into small steps that build and run on their own.

## Stack

| Piece | Choice |
|---|---|
| Framework | JUCE **9.0.7** (newest tag today), pinned by tag with CMake `FetchContent` |
| Language and build | C++20, CMake 3.22 or later |
| Formats | VST3 and Standalone on Windows (x64) and macOS, AU on macOS |
| Windows builds | Visual Studio compiler with the runtime built in, so Thomas installs nothing extra |
| Tests | Catch2 3.x for DSP and state, pluginval 1.0.4 for the built plugin |

## Code layout

```
CMakeLists.txt
src/
  PluginProcessor.*      audio callback, host tempo, state
  Parameters.*           5 host parameters (AudioProcessorValueTreeState)
  HiddenState.h          plain struct: die picks and locks
  RollEngine.*           (seed, weirdness, locks) -> new values; no audio code
  dsp/                   Stutter, Grit, Filter, Space, SafetyStage, BeatClock,
                         SoftClip and LoopGuard (shared by the effects)
  ui/                    PluginEditor, DieButton, LockableKnob, WeirdLever, PresetBar
  presets/               PresetManager and 8 factory presets
  standalone/            test app with file player
tests/
```

`RollEngine` and `dsp/` never touch the UI, so both can be tested without a host.

## Milestone 1: passthrough plugin with the UI

1. **Project skeleton.** `juce_add_plugin` with VST3, AU and Standalone, stereo in and out, no MIDI, plus a test target. Windows builds are set up here, because Thomas needs one at every gate. *Check: compiles on Windows and macOS, and audio passes unchanged.*
2. **Five parameters.** Knobs 1 to 4 and Weirdness, 0 to 1, with permanent IDs: `stutter`, `filter`, `grit`, `space`, `weird`. Changing an ID later breaks saved Live sets. *Check: all five can be automated in Live.*
3. **Window.** 16:9, scales with a locked aspect ratio. Four corner knobs, die, lever and preset bar, with the die and presets inactive. *Check: resizes cleanly and reopens.*
4. **Standalone file player.** Open, play and loop an audio file through the plugin, using a custom JUCE standalone app. JUCE's default one has no file player. *Check: a drum loop plays seamlessly.*
5. **Test harness.** Sample rate and buffer size matrix, pluginval, and an allocation detector around the audio callback. Tests run on the release build, with fast-math banned. *Check: green on the empty plugin.*

**Gate 1:** pluginval at strictness 5 passes on Windows, and Thomas loads the VST3 in Live.

## Milestone 2: four effects with manual knobs

Hidden values use fixed, musical defaults here. Safety comes first, so every effect is developed behind the finished final stage. Each effect also controls its own level, so the final stage rarely has to act.

6. **Final safety stage.** One `SafetyStage` class: invalid-value guard, then limiter, then soft clipper. No added latency. *Check: hot input never exceeds -1 dBFS; input below -2 dBFS is unchanged bit for bit; after one injected NaN the output mutes, then recovers.*
7. **Beat clock and section wrapper.** Tempo and position from the host, 120 BPM fallback, handling for loops and jumps. The wrapper smooths each knob and fades a section to a true bypass at 0. *Check: beat times are identical at every buffer size.*
8. **Grit.** Saturation and bitcrush blend, tone, oversampling for the saturation. A fixed gain curve offsets the drive. Oversampling is now the only source of latency, and it is reported as a constant. *Check: loudness stays within 2 dB across the knob on a drum loop, vocal and pad.*
9. **Filter.** `juce::dsp::StateVariableTPTFilter` with tempo-synced movement. Q capped at about 6, half compensation for resonance, then the shared soft clip. *Check: a full-scale sweep at maximum resonance stays below -1 dBFS at the filter's own output.*
10. **Space.** Tempo-synced delay, plus a small custom reverb. Both loops use the shared `LoopGuard`: feedback capped at 85%, soft saturation, DC blocker. *Check: 60 seconds of full-scale input at maximum feedback stays bounded, the tail decays, and no DC remains.*
11. **Stutter.** Preallocated capture buffer, 1/4 to 1/32 repeats, reverse, short linear crossfades at every repeat edge, changes applied on the next beat. Last because it needs the proven beat clock. *Check: slices land on the beat, and edges are no steeper than the source.*

**Gate 2:** with all knobs at 0 and input below -2 dBFS, output nulls against the input, on the full matrix of 44.1, 48 and 96 kHz and 32 to 2048 samples.

## Milestone 3: die, lever and locks

12. **Roll engine.** Seeded random picks, with ranges interpolated from Safe to Weird. *Check: thousands of seeded rolls stay in range, and Safe never picks reverse.*
13. **Safe handoff to audio.** Knob moves are sent to the host as proper automation gestures. Hidden values reach the audio thread through a lock-free queue. *Check: no allocation or lock in the audio callback.*
14. **Die, lever and locks in the UI.** Roll animation, right-click lock and padlock. *Check: locked sections are identical before and after 100 rolls.*
15. **Roll stress test.** 200 rapid rolls while audio runs, at full weirdness. *Check: no crash or runaway feedback, and the invalid-value guard never fires. If it does, that is a bug to fix, not a pass.*

**Gate 3:** Thomas tries a drum loop, a vocal and a pad, and flags dull rolls. Tune the ranges here, before presets depend on them.

## Milestone 4: presets and state recall

16. **State.** One versioned format for the five parameters, hidden values, locks and random seed, used by both Live sets and presets. *Check: save, reload and render; same input gives the same output.*
17. **Presets.** Eight factory presets built into the plugin, and "Save current" to a user folder. File access stays off the audio thread. *Check: presets survive a restart, and a damaged file is rejected safely.*
18. **Release check.** Full matrix, pluginval at strictness 5 then 10, `auval` for AU, license check, and code signing if it goes beyond Thomas.

**Gate 4:** every item under "Done when" in the spec passes.

## Findings that shape the plan

- **Final stage.** JUCE's built-in limiter compresses from -10 dB and clips at 0 dBFS, so step 6 is custom. The [safety review](SAFETY_REVIEW.md) replaced the look-ahead limiter from revision 1 with a simpler zero-latency design.
- **Thomas is on Windows.** Current JUCE dropped the MinGW compiler, so his build needs Microsoft's compiler on a Windows machine. It cannot come from bisu's Mac. He copies `Dice FX.vst3` to `C:\Program Files\Common Files\VST3` and rescans.
- **Live may list a sixth parameter.** JUCE's VST3 wrapper adds a standard Bypass parameter automatically. The plugin itself still defines five.
- **License.** JUCE is AGPLv3 or commercial. For closed source, Starter is free up to $20,000 revenue or funding over 12 months, and Indie covers up to $300,000 at $40 per user per month ([tiers](https://juce.com/get-juce/), [JUCE 9 EULA](https://juce.com/legal/juce-9-licence/)). The VST3 SDK bundled with JUCE is MIT licensed.

## How I read the unclear parts

- **"Fixed window, resizable"** means one page with a locked 16:9 shape that can be scaled.
- **-1 dBFS** means sample peak, not true peak.
- **Transport stopped:** beats keep running at the current tempo, so the effects still work when jamming.
- **Loading a preset** replaces everything, including locked sections. Locks only guard against rolls.
- **Automating Weirdness** moves the lever but makes no sound change until the next roll, because the die is not a host parameter.
