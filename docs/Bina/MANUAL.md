# Metcha Bina - Manual

[Español](MANUAL.es.md)

Two LFOs with drawable curves, always visible. 16 HP. The half-width version of [Quaterna](../Quaterna/OVERVIEW.md), with the same functions.

## Editing a curve

| Action | Result |
|---|---|
| Drag a point | Moves it. End points only move vertically |
| Drag a segment's small circle | Bends the segment |
| Double-click empty space | Adds a point (keep holding to drag it) |
| Double-click a point | Deletes it |
| Double-click the small circle | Straightens the segment |
| Shift + drag | Paints steps on the grid |
| Ctrl while dragging | Snaps to the grid (or releases it, if snap is on) |
| Right click | Menu: segment type (curve, S or parabola), shapes, copy, flip... |
| Ctrl+Z | Undo |

## Screen header

Click to act, or drag up and down to change the value directly:

| Area | Click | Drag |
|---|---|---|
| Number (1-2) | Turns the LFO on or off: greyed out, its outputs stay at 0 V | - |
| Speed | - | Changes RATE (Ctrl: fine) |
| FREE / TRIG / ONE | Next mode | Changes the mode |
| 0-10V / ±5V | Switches the range | Switches the range |
| GRID | Menu | Changes the divisions |
| SHAPE | Shape menu | Steps through the presets and your curves |

SHAPE holds waves, parabolas and curves, rhythms and steps. **My curves** saves the current curve: type a name and press Enter. They are stored in the shared `MetchaCurves.json` in the Rack user folder and are available in every patch in both Quaterna and Bina. Older curve files are read for compatibility and kept intact.

## Controls of each LFO

- **RATE**: 0.0078 to 128 Hz. With SYNC, 8 bars to 1/32, including triplets (T) and dotted (D).
- **PHASE**: shifts the reading position.
- **RISE**: fade-in after each trigger or reset, up to 10 s.
- **SMOOTH**: rounds corners and jumps, up to 1 s.
- **DEPTH**: output amount. Negative values invert the curve.
- **MODE**: FREE, TRIG (restarts on each trigger) and ONE (one pass per trigger, like an envelope).
- **SYNC**: follows the clock instead of Hz.

## Jacks

- **TRIG 1-2**: trigger. In FREE it only restarts RISE.
- **RATE 1-2 / ALL RATE**: 1 V/octave. With SYNC, whole octaves.
- **PHASE 1-2**: 10 V is one cycle.
- **RISE 1-2 / SMOOTH 1-2**: 0-10 V, added to the knob.
- **DEPTH 1-2 / ALL DEPTH**: 0-10 V, multiply the knob.
- **CLOCK**: one pulse per quarter note (change it in the module menu). Unpatched, the internal tempo is used, 120 BPM by default.
- **RESET**: restarts both LFOs and the clock count.
- **OUT 1-2**, **POLY** (both on one cable), **MIX** (average of the active ones) and **END 1-2** (1 ms pulse at the end of each cycle).

## Module menu

Theme (Pure, Mono, Grid), CLOCK pulse type, internal tempo and snap to grid.

## Modulation tools (2.0.4)

Right-click the module: Phase spread sets progressive offsets from LFO 1; custom values use 15-degree increments. Copy rate (including clock sync), Copy shape and Reset phases operate on all channels. Global presets save or load eight local slots and exchange JSON files; cables are not included. In each curve menu, Ping Pong traverses the curve forward and backward in one complete cycle; END fires at the end of that cycle. Smart Randomize varies the vertical points with adjustable intensity. My curves is shared between both modules and retains legacy files.
