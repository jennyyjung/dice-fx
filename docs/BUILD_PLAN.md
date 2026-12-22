# Dice FX: build plan

Version 3, 22 December 2026. Implements [SPEC.md](SPEC.md).

| Step | What | Status |
|---|---|---|
| 1 | Plugin shell, window, Standalone player, tests, Windows builds | Done. Thomas's PC lists the plugin |
| 2 | Reverse delay engine: Reverse, Pitch, Repeats, Drive, Reverb, Dry/Wet, Safety | Done, automated tests only |
| 3 | New controls, 10 random placeholder presets, "Save current" | Done, automated tests only |
| 4 | **Listening test in Live:** drum loop, vocal, pad | Next, needs Thomas |
| 5 | Tune by ear: control ranges, reverb size, crossfade length | After 4 |
| 6 | Replace the placeholders with ten named presets | After 5 |
| 7 | Release check: pluginval, macOS and AU, JUCE license, code signing if needed | Last |

## What to listen for in step 4

1. **Edges:** do slices join smoothly, or click?
2. **Timing:** do slices land on the beat, also after looping or jumping in the song?
3. **Level:** does the volume jump when changing presets, Drive or Dry/Wet?
4. **Pitch:** is the tape-style pitch musical, or do the doubled and skipped sounds bother you?
5. **Presets:** which of the ten are worth keeping, and which are dull?
