# RevRev: build plan

Version 7, 24 December 2026. Implements [SPEC.md](SPEC.md).

| Step | What | Status |
|---|---|---|
| 1 | Plugin shell, window, Standalone player, tests, Windows builds | Done. Thomas's PC lists the plugin |
| 2 | Reverse delay engine: Reverse, Pitch, Repeats, Drive, Reverb, Dry/Wet, Safety | Done, automated tests only |
| 3 | New controls, 10 random placeholder presets, "Save current" | Done, automated tests only |
| 4 | First listening test in Live | Done 22 December. No clicks or visual glitches. Best on ambient pads and sound design |
| 5 | A rhythm pattern for every module, and named presets | Done |
| 6 | Second listening test | Done 22 December. Patterns work. Halo suits drum loops but not pads, because its delays bleed across chord changes. Undertow suits pads, because the lower pitch leaves room for more harmonics |
| 7 | On/off for every module, chevrons on every menu, presets cut to Halo and Undertow | Built, automated tests only |
| 8 | The name RevRev, a chain of vertical blocks, and cat paws for sliders | Built, automated tests only |
| 9 | Bounce a reverse reverb: drop or catch a sound, preview it, drag the result out | Built, automated tests only |
| 10 | **Third listening test:** the new window, switches and chevrons in Live, and  dragging a sound in and out | Next |
| 11 | Release check: pluginval, macOS and AU, JUCE license, code signing if needed | Last |

## What to listen for

1. **Edges:** do slices join smoothly, or click?
2. **Timing:** do slices land on the beat, also after looping or jumping in the song?
3. **Level:** does the volume jump when changing presets, Drive or Dry/Wet?
4. **Pitch:** is the tape-style pitch musical, or do the doubled and skipped sounds bother you?
5. **Switches:** does turning each module off do what you expect, above all Time?
6. **Patterns:** which shapes feel good on which module, and which would you never use?

## vnext: don't build yet

bisu asked for these on 22 December, for a later version.

1. **Your own patterns:** draw a pattern, or import one.
2. **A constructed chain:** build a chain in which each module can be custom-sequenced.
3. **A new layout for the chain:** the modules now sit in a line, in the order of the signal. Moving them is still to come.

To settle before building:

- Can the blocks be moved, so the sound passes through them in a different order?
- Which files can be imported: MIDI clips, ShaperBox curves, or RevRev's own format?
- Are drawn patterns stored in the Live set, in a shared folder, or both? The pattern menus are fixed lists today, and saved sets refer to a pattern by its position, so drawn ones need their own storage.
- Can one module appear twice in the chain? Today each one exists once and has fixed automation names.
