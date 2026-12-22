# Dice FX: test sheet

For Live 12 on Windows, with a drum loop, a vocal and a pad. Turn Warp on for the drum loop, so it follows the beat.

## 1. Do the controls feel right?

Already checked automatically: all six controls can be grabbed and dragged up and down at three window sizes.

| Try this | Good | Notes |
|---|---|---|
| Drag each knob, the die and the Feedback slider | Smooth, no jumps, not too fast or slow | |
| Double-click each one | Goes back to its default | |
| Make the window small, then large | Still easy to grab and read | |
| Click the presets menu and Save current | Both respond on the first click | |

## 2. Do the controls work while playing?

Already checked automatically: every control changes the sound, and sweeping it adds no clicks.

| Try this | Good | Notes |
|---|---|---|
| Turn each control while the loop plays | You hear it change, with no clicks. **Time and Pitch wait for the next slice**, which is normal | |
| Record a knob move as automation, then play it back | The knob moves on screen and sounds the same | |
| Loop two bars, then jump around the song | Slices stay on the beat | |
| Stop the song | The repeats and reverb fade out | |
| Save, close and reopen the set | Every control comes back | |

## 3. Do the presets sound good?

Play the same loop through each one. Score it 1 to 5 and say **keep, change or drop**. One word on why is enough: dull, harsh, muddy, too loud, too busy, lovely.

| Preset | Dry/Wet | Time | Pitch | Feedback | Drive | Reverb | Patterns | Drums | Vocal | Pad | Keep, change or drop |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Low Tide | 53% | 1 bar | -7 | 19% | 11% | 47% | None | | | | Keep (was Random 02) |
| Glass Swell | 43% | 1/2 | +12 | 26% | 12% | 59% | None | | | | Keep (was Random 05) |
| Flicker Cloud | 40% | 1/16 | +5 | 75% | 0% | 78% | None | | | | Keep (was Random 07) |
| Soft Rewind | 45% | 1/4 | 0 | 8% | 0% | 42% | None | | | | Keep (was Random 09) |
| Slow Bloom | 62% | 1 bar | 0 | 30% | 0% | 70% | Dry/Wet: Rise | | | |  |
| Halo | 48% | 1 bar | +12 | 35% | 0% | 78% | Dry/Wet: Ripple, Reverb: Wave | | | |  |
| Undertow | 58% | 1/2 | -12 | 35% | 12% | 55% | Dry/Wet: Pump | | | |  |
| Fifth Light | 45% | 1/2 | +7 | 40% | 0% | 70% | Pitch: Tresillo | | | |  |
| Tape Drift | 52% | 1 bar | -5 | 25% | 12% | 50% | Pitch: Wave, Drive: Rise | | | |  |
| Loaded Dice | 55% | 1/4 | 0 | 30% | 10% | 50% | Dry/Wet: Tresillo, Time: Fall, Reverb: Pluck | | | |  |

### Patterns

Already checked automatically: every pattern changes the sound on every module, without clicks.

| Try this | Good | Notes |
|---|---|---|
| On a pad, set Dry/Wet to 60% and go through its patterns | The effect moves in rhythm, on the beat | |
| Set Pitch to +7 and choose Tresillo, then Wave | The pitch jumps, then glides | |
| Set Time to 1/4 and choose Fall | Slices get shorter through the bar | |
| Set Reverb to 70% and choose Pulse | The reverb rings on between pulses | |
| Loop one bar | The pattern starts at the start of the loop | |

## 4. Reverse reverb: in the rack, or frozen and bounced?

There are two separate questions here.

### Does freezing or bouncing change the sound?

It shouldn't. The engine gives the same result at different buffer sizes for all ten presets. To confirm it in Live:

1. Put a sample on an audio track in Arrangement View, starting on a bar line. Put Dice FX on the track, in an Audio Effect Rack if you like.
2. Select the clip and press **Ctrl+B** (Bounce to New Track). Live renders the clip with its effects to a new track and mutes the original.
3. Unmute the original. Put Live's **Utility** on the bounced track and turn on both phase buttons (**Ø**), left and right.
4. Play both together from the start of the clip. **Silence means they are identical.**

Start from the beginning of the clip. If you start in the middle, the live version hasn't recorded anything to reverse yet, so the first slice differs. The same goes for the first moments after a loop.

For freezing, use **Freeze Track** on the track's title bar and compare by ear. A frozen track can't be played next to its unfrozen self.

If the end sounds cut off after a bounce, drag the right edge of the new clip outwards. Live keeps the tail but trims the clip to its old length.

### Which way gives the best reverse reverb?

A real reverse reverb swells **into** a sound. A live plugin can't hear the future, so in the rack the swell always comes **after** the sound. Try all three on one vocal word or snare:

| Way | How | What to expect |
|---|---|---|
| **A. Dice FX alone** | Dry/Wet 100%, Time 1/2, Pitch 0, Feedback 0, Drive 0, Reverb 70% | Reversed swells in a room. The room itself isn't reversed |
| **B. Reverb first** | In the rack, put Live's Reverb before Dice FX. Dice FX as in A, but Reverb at 0 | The reverb tail is reversed too, so this is closer to the real thing |
| **C. Bounce and move** | Bounce B, then drag the new clip earlier until the swell ends on the word | The classic effect: the swell leads into the sound |

Use the rack for playing and trying ideas. Bounce when the swell has to land before a word.
