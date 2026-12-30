# Metcha Plexa - Manual

[Español](MANUAL.es.md)

Stereo multi-effect, 28 HP. Six slots on two paths that can cross, each slot with one effect, four independent drawable curves and one row of the step sequencer.

## How it works

1. The input feeds two paths, **A** and **B**. Each slot processes A, B or both.
2. A slot is **open** while its sequencer row plays a step or its GATE input is high. Closed slots let the sound through untouched. Delay, reverb and EXT keep their tail when they close.
3. Each slot has four **curves**, one for each of its three effect settings and MIX. They can modulate simultaneously.
4. At the end, the balance slider mixes A and B, and **MIX** blends the result with the dry input.

## The mouse on the screens

Click a value to act, or press it and drag up or down to change it, as in Quaterna and Bina. Hold Ctrl for fine changes. Right click opens the menu of whatever is under the mouse. Ctrl+Z undoes everything.

### ROUTE screen

| Area | Click | Drag up/down |
|---|---|---|
| Effect name | List of effects | Next or previous effect |
| Slot number | Turns the slot on or off | Moves it to A, both paths or B |
| Between two slots | Straight, cross or mix | Same |
| Slider on the right | Centers the balance | Up is A, down is B |
| Knob names | Selects the slot | - |

Drag an effect name horizontally to insert it at another slot; the intervening effects shift. Its settings, path, curves, grid and sequencer row move with it. Physical CV/GATE jacks and joins remain at their positions. Undo/redo treats the move as one action. Vertical dragging still selects effects.

### CURVE screen

Shows the selected target of the selected slot. Touch a knob or slot to select it, then use → target to switch between the three effect settings and MIX. Each target remembers its own drawing and DEPTH; previously enabled targets continue to modulate when you switch. Each effect type retains its curves and depths if you switch to another effect and back. New targets start with zero depth. Rate, mode and phase remain shared within the slot. All curves are saved in the patch; older patches restore their original selected curve and depth.

| Header | Click | Drag up/down |
|---|---|---|
| Number | Turns the slot on or off | - |
| Rate | List | 8 bars to 1/32 with triplets (T) and dotted (D); in FREE, 0.0078 to 64 Hz |
| Mode | Next mode | Same |
| → target | Next target | Same |
| Third setting | List | Changes it (filter type, drive model, damping...) |
| SHAPE | Shape menu | Steps through the shapes |

Modes: **SYNC** follows the clock, **TRIG** restarts each time the slot opens, **ONE** plays once each time it opens, **FREE** runs in Hz.

| On the curve | Result |
|---|---|
| Drag a point / a small circle | Moves the point / bends the segment |
| Double-click | Adds or deletes a point |
| Shift + drag | Paints steps on the grid |
| Ctrl while dragging | Snaps to the grid (or releases it, if snap is on) |
| Right click | Segment type, shapes, copy, flip, grid |

**My curves** saves the current curve: type a name and press Enter. They are stored in `MetchaPlexa.json` in the Rack user folder.

### STEPS screen

| Action | Result |
|---|---|
| Click a step | Turns it on or off |
| Drag sideways | Paints or erases several steps |
| Drag a step up or down | Its probability, in 5% increments |
| Click a row number | Selects that slot |
| Right click on a row | Fill, Euclidean, random, shift, copy and paste |

Header: number of steps (1 to 32), step length (1/4 to 1/32), swing (50 to 75%), **VARY** and **LOCK**. A click on VARY creates a variation: each step can flip with the percentage shown. Its menu goes back to the original pattern or keeps the variation. LOCK protects the pattern from variations; you can also protect single rows from their menu.

## Effects

The first two settings are the upper knobs of each slot. The third one is in the CURVE header.

| Effect | Settings |
|---|---|
| FILTER | Cutoff, resonance, type (LP24, LP12, BP, HP, NOTCH) |
| FORMANT | Vowel (A-E-I-O-U), shift ±12 semitones, sharpness |
| COMB | Tuning, feedback (positive or negative), damping |
| DRIVE | Drive, tone, model (SOFT, HARD, TUBE, FOLD, DIODE, FUZZ), 4x oversampling |
| CRUSH | Bits, sample rate, jitter |
| PHASER | Frequency, feedback, rate |
| CHORUS | Rate, depth, flanger amount |
| PITCH | Pitch in semitones, grain size, detune |
| DELAY | Time, feedback, color |
| REVERB | Size, decay, damping |
| STUTTER | Length, pitch ±24 semitones, decay of the repeats |
| AMP | Level, pan, stereo width |
| EXT | Send level, return level, stereo width |

DELAY and STUTTER times are clock divisions, or milliseconds from the slot menu (**Time in**).

**EXT** sends the slot's sound to SEND and replaces it with what comes back through RTN. Both jacks carry stereo on one 2-channel cable (use a merge/split module for mono gear). The first slot set to EXT uses them. With nothing in RTN the sound passes through.

## Panel controls

- **DEPTH**: how far the selected curve moves its target. Negative values invert it; at the center the curve does nothing.
- **MIX** (slot): dry/wet of that effect.
- **CV**: ±10 V cover the whole range. By default it moves the first setting; choose another one in the slot menu.
- **GATE**: opens the slot while high, even on empty steps.
- **IN L / R**: with only L patched, R copies it. L also accepts a 2-channel stereo cable.
- **CLOCK**: one pulse per quarter note (change it in the module menu). Unpatched, the internal tempo is used, 120 BPM by default.
- **RESET**: back to step 1.
- **VARY**: each trigger creates a new variation.
- **SCENE**: reserved for a later version. It does nothing yet.
- **MIX** and its **CV**: dry/wet of the whole module.
- **CURVES**: the selected curve of each of the six slots on one polyphonic cable, 0-10 V.
- **OUT L / R**: stereo output.

## Module menu

Output level, theme (Pure, Mono, Grid), CLOCK pulse type, internal tempo, snap to grid and **Start from a clean chain**, which turns every slot off, in series, with all steps on and no curve depth. **Randomize** creates new effects, curves and patterns without touching the general level or MIX.
