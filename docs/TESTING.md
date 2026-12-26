# RevRev: test sheet

For Live 12 on Windows, with a drum loop, a vocal and a pad. Turn Warp on for the drum loop, so it follows the beat.

## 1. Do the controls feel right?

Already checked automatically: all six controls can be grabbed and dragged at three window sizes, one click switches each module but Dry/Wet off and on, and the chevrons step through every menu.

| Try this | Good | Notes |
|---|---|---|
| Open a set saved with Dice FX | It opens in RevRev with the same settings | |
| Drag each paw, then press above and below it | Smooth, no jumps, not too fast or slow | |
| Double-click each one | Goes back to its default | |
| Make the window small, then large | Still easy to grab and read | |
| Click the presets menu and Save current | Both respond on the first click | |
| Click each power button (Dry/Wet has none), then click each name | The module turns grey, then back | |
| Click ‹ and › on the presets and patterns, then click the middle of the menu | The chevrons step, the middle opens the list | |

## 2. Do the controls work while playing?

Already checked automatically: every control changes the sound, and sweeping it adds no clicks.

| Try this | Good | Notes |
|---|---|---|
| Turn each control while the loop plays | You hear it change, with no clicks. **Time and Pitch wait for the next slice**, which is normal | |
| Switch each module off and on while the loop plays | You hear it leave and return, with no clicks. With Time off, nothing is reversed and the effect follows the track closely | |
| Right-click a module, then right-click it again | The others switch off, then come back | |
| Record a paw move as automation, then play it back | The paw moves on screen and sounds the same | |
| Loop two bars, then jump around the song | Slices stay on the beat | |
| Stop the song | The repeats and reverb fade out | |
| Save, close and reopen the set | Every control comes back | |

### Moving modules

Already checked automatically: all 120 orders stay safe and die away, moving a module adds no clicks, and the standard order sounds exactly as in 0.8.0.

| Try this | Good | Notes |
|---|---|---|
| Drag a module by its name, slowly and then fast | It stays under the mouse, and the others make way smoothly | |
| Drag one past Dry/Wet | It stops before it | |
| Click a name, and drag a paw | The module switches, the paw moves, and no module changes place | |
| Drag Reverb in front of Time while the loop plays, with Reverb at 70% | The reverb tail is reversed too, with no click on the change | |
| Drag Drive before and after Reverb, with both up | You hear the difference | |
| Set Pitch to +7 and drag it away from Time | Grainier, but still in tune | |
| Press undo in Live after a move | The module goes back | |
| Save, close and reopen the set | The order comes back | |

## 3. Do the presets sound good?

Play the same loop through each one. Score it 1 to 5 and say **keep, change or drop**. One word on why is enough: dull, harsh, muddy, too loud, too busy, lovely.

| Preset | Dry/Wet | Time | Pitch | Feedback | Drive | Reverb | Patterns | Drums | Vocal | Pad | Keep, change or drop |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Halo | 48% | 1 bar | +12 | 35% | 0% | 78% | Dry/Wet: Ripple, Reverb: Wave | | | | Keep, for drum loops |
| Undertow | 58% | 1/2 | -12 | 35% | 12% | 55% | Dry/Wet: Pump | | | | Keep, for pads |
| Sunbeam | 50% | 1/2 | +12 | 35% | 0% | 72% | Dry/Wet: Pump | | | | |
| Moonwell | 55% | 1 bar | -12 | 30% | 6% | 78% | Dry/Wet: Ripple, Reverb: Wave | | | | |
| Paper Kite | 46% | 1/4 | +12 | 45% | 0% | 65% | Dry/Wet: Tresillo, Reverb: Wave | | | | |
| Deep End | 60% | 1 bar | -12 | 40% | 18% | 60% | Dry/Wet: Rise, Drive: Wave | | | | |
| Fifth Cloud | 48% | 1/2 | +7 | 38% | 0% | 80% | Dry/Wet: Ripple, Feedback: Wave | | | | |
| Slow Tide | 56% | 1 bar | -5 | 32% | 10% | 66% | Dry/Wet: Wave, Reverb: Rise | | | | |
| Skylark | 45% | 1/8 dotted | +12 | 50% | 0% | 70% | Dry/Wet: Pluck, Reverb: Ripple | | | | |
| Cat Nap | 54% | 1/2 | -12 | 28% | 8% | 70% | Dry/Wet: Pump, Pitch: Stairs | | | | |

### Patterns

Already checked automatically: every pattern changes the sound on every module, without clicks.

| Try this | Good | Notes |
|---|---|---|
| On a pad, set Dry/Wet to 60% and go through its patterns | The effect moves in rhythm, on the beat | |
| Set Pitch to +7 and choose Tresillo, then Wave | The pitch jumps, then glides | |
| Set Time to 1/4 and choose Fall | Slices get shorter through the bar | |
| Set Reverb to 70% and choose Pulse | The reverb rings on between pulses | |
| Loop one bar | The pattern starts at the start of the loop | |

## 4. Does the bounce fit into Live?

Already checked automatically: the swell ends exactly where the sound starts, the file is a whole number of bars, Catch and Preview work, and Preview never goes over -1 dBFS. bisu dragged a bounce into a Live track on a Mac on 24 December. **Dragging samples in, and all of this on Windows, has not been tried.**

| Try this | Good | Notes |
|---|---|---|
| Drag a sample from Finder or Explorer onto the window | Its waveform appears, and the reverse one under it | |
| Drag a downloaded sample from the Splice app onto it | The same | |
| Consolidate a clip in Live, then drag the new file onto it | The same | |
| Drag one of your own samples from Live's browser onto it | The same. If nothing happens, use Catch. Splice sounds in Live's browser can't be dropped on plugins | |
| Press Catch, then play the track | It records from the first sound and stops with the song | |
| Press Preview with Reverse, then with Both | The track is silent during the preview. The swell leads into the sound | |
| Move a paw during Preview | The sound changes without a click | |
| Drag the Reverse row onto an audio track, its start as many bars before the sound as the row says | The swell ends on the sound. If it doesn't, turn Warp off on the clip | |

## 5. Reverse reverb: in the rack, or frozen and bounced?

There are two separate questions here.

### Does freezing or bouncing change the sound?

It shouldn't. The engine gives the same result at different buffer sizes for both presets. To confirm it in Live:

1. Put a sample on an audio track in Arrangement View, starting on a bar line. Put RevRev on the track, in an Audio Effect Rack if you like.
2. Select the clip and press **Ctrl+B** (Bounce to New Track). Live renders the clip with its effects to a new track and mutes the original.
3. Unmute the original. Put Live's **Utility** on the bounced track and turn on both phase buttons (**Ø**), left and right.
4. Play both together from the start of the clip. **Silence means they are identical.**

Start from the beginning of the clip. If you start in the middle, the live version hasn't recorded anything to reverse yet, so the first slice differs. The same goes for the first moments after a loop.

For freezing, use **Freeze Track** on the track's title bar and compare by ear. A frozen track can't be played next to its unfrozen self.

If the end sounds cut off after a bounce, drag the right edge of the new clip outwards. Live keeps the tail but trims the clip to its old length.

### Which way gives the best reverse reverb?

A real reverse reverb swells **into** a sound. A live plugin can't hear the future, so in the rack the swell always comes **after** the sound. The two rows below the modules do that for you, see part 4. By hand, try all three on one vocal word or snare:

| Way | How | What to expect |
|---|---|---|
| **A. RevRev alone** | Dry/Wet 100%, Time 1/2, Pitch 0, Feedback 0, Drive 0, Reverb 70% | Reversed swells in a room. The room itself isn't reversed |
| **B. Reverb first** | In the rack, put Live's Reverb before RevRev. RevRev as in A, but Reverb at 0 | The reverb tail is reversed too, so this is closer to the real thing |
| **C. Bounce and move** | Bounce B, then drag the new clip earlier until the swell ends on the word | The classic effect: the swell leads into the sound |

Use the rack for playing and trying ideas. Bounce when the swell has to land before a word.
