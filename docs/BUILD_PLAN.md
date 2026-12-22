# Dice FX: build plan

Version 4, 22 December 2026. Implements [SPEC.md](SPEC.md).

| Step | What | Status |
|---|---|---|
| 1 | Plugin shell, window, Standalone player, tests, Windows builds | Done. Thomas's PC lists the plugin |
| 2 | Reverse delay engine: Reverse, Pitch, Repeats, Drive, Reverb, Dry/Wet, Safety | Done, automated tests only |
| 3 | New controls, 10 random placeholder presets, "Save current" | Done, automated tests only |
| 4 | First listening test in Live | Done 22 December. No clicks or visual glitches. Best on ambient pads and sound design |
| 5 | A rhythm pattern for every module, and ten named presets: the four that sounded good, plus six in their style that use patterns | Built, automated tests only |
| 6 | **Second listening test:** the patterns and the six new presets | Next |
| 7 | Release check: pluginval, macOS and AU, JUCE license, code signing if needed | Last |

## What to listen for

1. **Edges:** do slices join smoothly, or click?
2. **Timing:** do slices land on the beat, also after looping or jumping in the song?
3. **Level:** does the volume jump when changing presets, Drive or Dry/Wet?
4. **Pitch:** is the tape-style pitch musical, or do the doubled and skipped sounds bother you?
5. **Presets:** which of the six new ones are worth keeping, and which are dull?
6. **Patterns:** which shapes feel good on which module, and which would you never use?
