# Dice FX: safety architecture review

> Written for the earlier multi-effect version. Dice FX is now a single reverse delay, which kept the final stage, the feedback protection and the crossfades from this review. The filter section no longer applies.

21 December 2026. Question: which level-safety parts are necessary, and how should they fit together?

**Verdict:** keep every protection bisu listed. Cut the look-ahead limiter from the earlier plan. Build the final stage as one small class with zero added latency.

Numbers come from [a small C++ prototype](prototypes/safety_bench.cpp) using sine tones and synthetic peaks at 44.1 and 96 kHz. They have not been checked on music yet.

## Inside each module

| Part | Without it | With it | Decision |
|---|---|---|---|
| Grit gain compensation | More drive means louder | To be measured in step 8 | **Keep.** Fixed curve per drive setting, no level follower |
| Filter resonance control | +20 dB peak at Q 10 | See below | **Keep, using both of your options** |
| Space: feedback cap | At 100% or more the loop grows forever | Stable | **Keep** at 85%, as in the spec |
| Space: saturation in the loop | +16.5 dB build-up, even at 85% | Below 0 dBFS | **Keep.** The cap alone is not enough |
| Space: DC blocker in the loop | A 0.1 offset grows to 0.67 | Removed | **Keep** |
| Stutter crossfade | Jump of 1.73 at the repeat edge | 0.03, close to the tone's own 0.028 | **Keep.** Linear, because equal-power can add up to 3 dB on matching material |

**Filter.** Full compensation holds the peak at 0 dB but thins the bass by almost 20 dB at Q 10. Soft-clipping alone colors loud sounds all the time. So: cap Q at about 6, compensate by half (in dB), and soft-clip only what is left above -2 dBFS.

**Reverb.** JUCE's built-in reverb keeps its feedback loop private, so saturation and a DC blocker cannot go inside it. Space needs a small custom reverb. Delay and reverb then share the same loop protection code.

## Final stage

| Design | Sustained +9 dB tone | Distortion on it | Stray 0.3 ms peak | Ducking after the stray peak |
|---|---|---|---|---|
| Nothing | +9.0 dBFS | 0% | +3.3 dBFS | none |
| Soft clipper only | -1.0 | **32%** | -1.0 | none |
| Limiter only (1 ms attack) | **+4.7** at the start | ~0% | **+2.9** | 0.6 dB |
| **Limiter, then clipper** | **-1.0** | **~0%** | **-1.0** | **0.6 dB** |
| Look-ahead limiter | -2.0 | ~0% on this tone | -2.0 | 3.8 dB, plus 1.5 ms latency |

The limiter and clipper are each necessary, because each fails alone where the other works. Together they make look-ahead unnecessary.

The stage is still needed with every module behaving: Space adds its wet signal to the dry one, so two safe signals can sum to +6 dB.

### Design

```
chain output -> InvalidGuard -> Limiter -> SoftClipper -> out
```

One `SafetyStage` class, about 100 lines, no allocation, no added latency.

1. **Invalid-value guard.** Runs first, because one NaN would also corrupt the limiter. On NaN, infinity or anything above +40 dBFS it mutes at once, resets every effect, then fades back in once the signal is clean. The reset is essential: in the test, one bad sample made every later output invalid.
2. **Limiter.** Stereo-linked, threshold -2 dBFS, 1 ms attack, 20 ms hold, 100 ms release. Handles sustained overs.
3. **Soft clipper.** Untouched below -2 dBFS, then curves to a hard maximum of -1 dBFS. Handles what slips past the limiter's attack.

The clipper goes last. If it came first, it would crush sustained overs before the limiter could turn them down. Both start at -2 dBFS, so a settled limiter never leans on the clipper.

**Transparency:** below -2 dBFS the stage changed nothing, bit for bit. Above that it acts, even with all knobs at 0. That follows from the spec's -1 dBFS rule.

## Cut or merged

- **Look-ahead limiter:** cut. It adds latency and ducks longer after a stray peak.
- **`juce::dsp::Limiter`:** not used. It compresses from -10 dB and clips at 0 dBFS.
- **NaN guard in every module:** merged into the single final guard, which resets them all.
- **Limiter in every module:** not needed. The fixes above control level at its source.

## Build rule

Never compile with fast-math. With GCC it removed the `isfinite` check completely, which would silently disable the guard. A test will feed in a NaN on the release build to prove the guard is alive.
