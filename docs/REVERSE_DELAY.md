# What makes up a reverse delay

22 December 2026. The research behind the current RevRev, and how each part became a control.

## How it works

A normal delay plays your sound again later. A reverse delay keeps recording, and at every beat it plays the last slice **backwards**. Hits turn into swells that rise and then cut off.

Every design has to answer four questions.

| Question | What others do | RevRev |
|---|---|---|
| How long is a slice? | [Eventide H90](https://cdn.eventideaudio.com/manuals/h90/1.9.7/content/algorithms/delay.html): free time or synced, up to a whole note | Synced, 1/32 to 1 bar, locked to Live's beat grid |
| How are slices joined? | H90: crossfade from 2 to 200 ms. Short is more rhythmic, long is smoother | 20 ms crossfade |
| Do repeats stay backwards? | [A Stanford (CCRMA) paper](https://ccrma.stanford.edu/~jingjiez/portfolio/echoing-harmonics/pdfs/A%20Pitch%20Shifting%20Reverse%20Echo%20Audio%20Effect.pdf) shows both ways. Feeding the output back into the reverser flips every other repeat forwards. A separate echo keeps them all backwards | A separate echo, so every repeat stays reversed |
| What colors it? | [Walrus Lore](https://www.premierguitar.com/gear/reviews/walrus-lore-review): reverse delay into reverb, plus octave modes | Pitch, drive and reverb |

## The modules

This is the standard order. [All but Dry/Wet can be moved](SPEC.md#moving-modules).

```
in ─┬─ Reverse + Pitch ─ Repeats ─ Drive ─ Reverb ─┐
    └────────────────── dry ───────────────────────┴─ Dry/Wet ─ Safety ─ out
```

| Module | Control | What you hear | How it works |
|---|---|---|---|
| **Reverse** | Time | 1/32 and 1/16 stutter, 1/8 and 1/4 are rhythmic, 1/2 and 1 bar are long swells | Records all the time. On each grid line a new read point starts at "now" and runs backwards |
| **Pitch** | Pitch | -12 is dark and slow, +12 is bright and shimmery | Reads the slice slower or faster, like tape |
| **Repeats** | Feedback | More echoes, each one darker | An echo of the same length, capped at 85%, with a tone filter, DC blocker and soft clip in the loop |
| **Drive** | Drive | Warm saturation up to about halfway, then hard distortion | One curve that gets steeper and sharper, with fixed gain compensation |
| **Reverb** | Reverb | Blurs the slices into a wash | JUCE's built-in reverb. More also means a bigger room |
| **Mix** | Dry/Wet | 0 is your untouched sound, 100 is only the effect | Keeps the level steady across the range |

Each module can also follow a rhythm pattern. [SPEC.md](SPEC.md#patterns) explains what that does.

Saturation and distortion share one control, because they are the same process at different strengths.

## Two side effects to know

- **Pitch changes how much is played.** At +12 a slice covers twice as much of the past, so some sounds are heard twice. At -12 it covers half, so some are skipped. A separate pitch shifter would avoid this, but adds its own artifacts.
- **Pitch and time wait for the next slice.** Turning them never cuts a slice short, so there are no clicks.
