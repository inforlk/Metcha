# Metcha Gemina: Manual - 2.0.4

**2.0.2 compatibility:** Parameter and input IDs have been reordered. Earlier patches may restore incorrect control settings or connections; use the updated Gemina Basic patch. Preset-bank format is unchanged.


[Español](MANUAL.es.md) · [Back to README](../README.md)

Metcha Gemina is a dual digital wavetable oscillator for VCV Rack 2 (28 HP). Oscillator 1
and oscillator 2 read from wavetable banks, and a **join mode** joins them into MAIN.
Oscillator 2 is also on OSC 2. Around them are FM, tilt, chords, percussion, an echo, a
vocoder, a wavefolder, a logic pulse output and 256 factory sounds.

## Interface and presets

Gemina has three minimalist panel themes: **Pure** (graphite and white), **Mono** (ivory and warm light), and **Grid** (dark and teal). Choose a theme in **8 - Panel Theme**, or set it as the default for new modules. The LCD and nine indicators follow the theme.

Click the LCD or right-click the module to open the same menu:

1. OSC 1 Wavetable
2. OSC 2 Wavetable
3. JOIN mode
4. Chord type
5. MACRO destinations
6. Presets (search, categories, favorites and management)
7. Sound tools (randomize, Undo/Redo, A/B)
8. Panel Theme
9. Display (text, oscilloscope, spectrum, animation, brightness)
10. Audio quality
11. WAV import / export
12. FX (mode, time source and feedback)
13. Quick guide

There are 256 factory sounds and 128 personal slots (384 total). Factory slots are 1–64 and 129–320; user slots are 65–128 and 321–384. See the [factory preset catalogue](PRESETS.csv). Percussion requires a trigger at SYNC/TRIG. Search by name, number or category, mark favorites, rename and classify, or import/export banks. Save to a chosen slot with confirmation.

The **6 - Presets** menu is organized into eight numbered sections: **1 - Browse / Search** (All presets, Factory presets, FX factory sounds, User presets), **2 - Categories** (alphabetical), **3 - Favorites**, **4 - Recent presets**, **5 - Preview presets**, **6 - Random preset**, **7 - Manage presets** (including factory reset), and **8 - Initialize sound (INIT)**.

Under **6 - Presets → 6 - Random preset**, choose a factory sound, a favorite or a category. Each preset browser also provides **Random matching preset**, respecting the current search and filters. When there is more than one candidate, it avoids immediately loading the current preset again. **Initialize sound (INIT)** starts with the default sound without overwriting any preset, changing the CV attenuators or disconnecting cables. It exits preset mode (STEP and MORPH no longer act until preset mode is entered again); Undo restores the previous sound.

**Preview presets** (menu 6): choose a sound to audition, then turn the encoder to audition other slots. The LCD shows PREVIEW. Press CYCLE / LOAD or choose **Keep previewed sound** to commit the audition (including any main-knob edits); press the encoder or choose **Cancel preview - restore sound** to restore the previous unsaved sound. STEP and MORPH pause while auditioning; other sound/menu edits cancel the audition. Saving a patch during preview stores the original sound, without interrupting playback. **Recent presets** lists the eight most recent distinct manual loads (including accepted previews), saved in the patch; STEP and unaccepted previews do not enter this list.

To protect a slot, select it and choose **6 - Presets → 7 - Manage presets → Lock selected preset**. Locked entries show [L] in the browser. Unlock before overwriting. Both SAVE paths, imported banks and factory reset skip protected slots; rename/category/favorite edits are still allowed. Locks are stored in patches and exported banks; older banks without the optional lock flag still import. Back up the shared custom WAV separately.

Under **7 - Sound tools → Smart randomize → Randomize amount**, select 25%, 50%, 75% or 100% (default), then **Generate new sound**. Lower amounts move continuous controls only partway towards a random target and reduce the chance of changing discrete modes; locked control groups remain unchanged. Hover the controls for native Rack tooltips. Under **9 - Display → Control tooltips**, toggle the extended descriptions (on by default, saved per module in the patch). Native names and values remain available according to Rack’s tooltip preference.

Use the explicit MACRO destinations menu to route modulation. Undo/Redo covers the last quick sound change; A/B compares two temporary sound snapshots (eight main knobs and sound settings, not cables, CV attenuators, external CV or stored banks). Use **7 - Sound tools → Start new A/B comparison** to take the current sound as A. Switch to B, edit, then switch between A and B. The display briefly shows both sides and highlights the active one. Starting a new comparison replaces the temporary snapshots, not the preset bank. Smart randomize can lock selected control groups; pitch is locked by default. Back up your patches and banks before installing.

## 1. Quick start

1. Patch a 1 V/oct CV into **V/OCT 1** and **MAIN** to your mixer.
2. Turn **SHAPE 1** to move through the 8 waves of the bank.
3. Press **TABLE** and turn the encoder to choose another bank.
4. Press **JOIN** and turn the encoder to hear how oscillator 2 changes MAIN.
   Move **RATIO** to change oscillator 2's pitch.

Open `patches/Gemina Basic.vcv` from the 2.0.4 build for a ready-made example. The Audio module will use Rack’s default device; select your own driver and device there if needed.

## 2. The display and the encoder

The display shows the currently selected setting, preset, wavetable or JOIN mode. Moving a knob briefly shows its value and a unipolar or bipolar value bar; SHAPE shows the interpolated waveform and MACRO retains its routing targets. The display returns to the previous view after the edit. An asterisk marks changes to the eight preset knobs or sound settings relative to the loaded preset (INIT is unsaved). CV and attenuators do not alter this marker; merely browsing a different slot does not change the loaded sound. In preset mode, SELECT identifies a slot not yet loaded. Turn the encoder to edit the selected setting and click it to enter or leave **preset mode** (indicated by the theme-colored light). Click the LCD to open the numbered menu.


## 3. Left buttons

| Button | Presses | Setting |
|---|---|---|
| TABLE | 1st / 2nd | Bank of oscillator 1 (`1:Basic1`) / oscillator 2 (`2:FM1`) |
| SYNC (+ PULSE) | 1st / 2nd | Sync mode / PULSE output source |
| AUX | 1 | What the AUX input does |
| CYCLE | 1st / 2nd / 3rd | CYCLE of osc 1 / CYCLE of osc 2 / chord type |

**Banks** (32 families × 4 variants, all made by this plugin): Basic, Harm, Formt, PWM,
FM, Sync, Fold, Grain, Bits, Chip, Organ, Metal, Reso, Noise, Phase, Vox, Strng (bowed
string), LFO (shapes for modulation),
Vintage, Glass, Choir, Brass, Reed, Acid, Drone, Spectral, Digital, Pluck, Organics, Sub, Hybrid and Chaos.

**CYCLE** (1, 2, 4, 8): the oscillator plays 1, 2, 4 or 8 waves in a row in one cycle, so
the pitch drops by that factor and the timbre becomes a sequence of waves.

**Sync modes**: Sy:Reset (reset both), Sy:Half (halve the phases), Sy:Rvrse (reverse
direction), Sy:Wait (play one cycle and wait), Sy:Kick (push the phases), Sy:1>2 (osc 1
resets osc 2), Sy:2>1 (osc 2 resets osc 1), Sy:Off. The sync source is the SYNC/TRIG jack,
or oscillator 1 when **SYNC 1** is on.

**PULSE sources**: p1+ (osc 1 positive), cyc (end of cycle of osc 1, default), p2+, p2-,
or, and, xor, bits (glitch bit).

**AUX**: Aux:Phs (phase modulation of osc 2), Aux:Join (AUX replaces osc 2 in the
join), Aux:Shap (AUX scans the wavetable of osc 2), Aux:Voc (AUX is the modulator,
MAIN the carrier).

## 4. Right buttons and MACRO

| Button | Setting | Range |
|---|---|---|
| JOIN | How the oscillators are joined | solo, mult, low, flip, weav, and, xor, bits, add, sub, max, or, nand, mrph, fold, phas |
| TILT (DRIVE in chord mode) | Phase feedback of osc 1 / chord saturation | 0–99 |
| FX | Echo amount (99 = freeze in Classic; fully wet in Clean / Ambient) | 0–99 |
| DETUNE / DECAY | Detune of the chord voices / percussion decay | 0–99 |

Press a right button to show its setting. Use **5 - MACRO destinations** in the LCD menu to enable or disable a route. With MACRO on, the display shows the base value and the MACRO offset, for
example `ti:03-00`, and the MACRO knob and CV move the value up and down.

**Join modes**: *solo* (osc 1 alone), *mult* (multiply), *low* (the lower of the two),
*flip* (positive half of osc 1, negative half of osc 2), *weav* (interleaved bits), *and*,
*xor* (bitwise on 16-bit values), *bits* (a latching bit pattern that also bumps the phases).

**Echo (menu 12)** works with or without CHORD. Press FX and turn the PRESET encoder to set the amount (0–99), or assign FX to MACRO from menu 5.

- **Classic** (default): original comb/resonator and echo mix, linked feedback and freeze at 99. Existing patches and factory presets retain their original sound.
- **Clean**: one delay tap, independently adjustable feedback (0–95%, default 50%), with low-frequency and high-frequency damping in the feedback path. At 99 the signal is fully wet, not frozen.
- **Ambient**: three taps at half, three quarters and the full delay time, with darker feedback for denser repeats. The output remains mono per polyphonic channel.

In Clean and Ambient, the echo follows the chord drive and PERC envelope, so repetitions can continue after a percussion hit. Amount 0 is dry; feedback 0 gives one pass of the selected taps. Choose feedback in menu **12 - FX → Feedback (Clean / Ambient)**.

**Time source**: choose **OSC 2 period** (default, RATIO and V/OCT 2 set the delay, up to 8 seconds) or an external clock at **SYNC/TRIG** (first polyphonic channel). Choose Clock x 1/4, x 1/2, x 1, x 2 or x 4. Two rising edges, 20 ms to 8 s apart, establish the period; the delay is limited to 8 s. If the clock is disconnected, invalid or stopped for more than three measured periods, the delay returns to the oscillator period. Changes glide smoothly. For clock-only use, choose SYNC Off and STEP Off and leave PERC disabled unless triggering is desired. The input retains its normal sync, percussion and sequencing behavior.

Mode, timing and feedback are saved with the patch and presets, and participate in Undo/Redo, A/B and MORPH. Smart randomize preserves these three choices.

## 5. Toggle buttons

| Button | Light | Function |
|---|---|---|
| SYNC 1 | theme color | Oscillator 1 syncs oscillator 2 with the selected sync mode |
| CHORD | theme color | Osc 1 becomes 8 voices playing the chord type; TILT becomes DRIVE |
| QUANT | theme color | RATIO snaps to 16 ratios: 1/8, 3/16, 1/4, 5/16, 3/8, 1/2, 5/8, 3/4, 1, 5/4, 3/2, 2, 3, 4, 6, 8 |
| LFO | 1 / 2 | Steps through osc 2 LFO → osc 1 LFO → both → off (128 times lower) |
| PERC | theme color | MAIN goes through a decay envelope fired by SYNC/TRIG |

QUANT only quantizes RATIO. V/OCT 2 still controls the second oscillator.

## 6. Preset mode

Click the encoder: the preset light turns on and the display shows the preset slot. Turn
the encoder to choose one of 384 slots.

- **SAVE**: press, turn the encoder right to `Save?` yes, press again to store.
- **LOAD**: loads the slot.
- **MORPH**: MACRO fades from the panel (`Pnl`) to the chosen preset (`Prs`).
- **STEP**: press repeatedly for mode (off, forward, reverse, forward/reverse, random,
  MACRO), first slot, last slot and clock divider. Each SYNC/TRIG trigger then steps the presets.

Click the encoder again to go back. Presets are stored in the patch. Right-click →
*Reset presets to factory* restores unlocked factory presets and clears unlocked user slots (export first), including Init, GlassFM, RingBell,
PongBass, XorGrit, Chord7, MinPad, PercKick, SyncLead, Glitch, EchoComb, FoldSaw, TiltFb,
VoxTalk, ChipArp, LFOwob, Cello, StrChord, LFOramp.

## 7. Inputs and outputs

- CV inputs (RATIO, FM 2>1, FOLD CV, SHAPE 1, SHAPE 2): 10 V = full knob range, scaled by
  the attenuator beside each jack. MACRO CV: ±5 V = full range.
- FM 1 and AUX: audio inputs, ±5 V. The upper yellow light in the OUT block shows when they go over 5 V.
- V/OCT 1 / V/OCT 2: 1 V/oct; V/OCT 2 follows V/OCT 1 when nothing is patched.
- SYNC/TRIG: rising edge over about 0.3 V.
- FOLD input: wavefolder source, normalled to MAIN.
- Outputs: MAIN, OSC 2 and FOLD are ±6 V audio; PULSE is 0 / 5 V.

## 8. Lights

- Theme-colored light above the encoder: preset mode.
- The two lights in the OUT block: input peak and pulse output; in LFO mode they follow
  the LFOs.
- Toggle lights as listed above.

## 9. Panel

Gemina has three panel themes: Pure, Mono and Grid, selected under **8 - Panel Theme**. By default, the display plays a short GEMINA intro (about 2.6 s) only when a new module is inserted. Opening a saved patch goes straight to the operational display; changing presets or themes does not restart the intro. Disable it in **9 - Display → Startup animation**.

## 10. Audio quality

Right-click the module and choose **Audio quality**. Eco (2×, linear) is the default, including for older patches. Normal (4×) and Ultra (8×) use cubic interpolation and more CPU. Oversampling applies to the oscillators, JOIN and FOLD. The setting is saved per module in the patch. Higher settings can change the timbre and filter latency. Bank changes crossfade over 5 ms. Preset loads and quality switches use a 2 ms ramp on audio outputs, leaving PULSE unchanged.

## Additional controls and features

Right-click to choose either oscillator's bank (128 banks of eight waves), activate any of 96 chords or select one of 16 JOIN modes. ADD and SUB halve the sum and difference, MAX takes the higher signal, OR and NAND combine bits, MORPH blends with MACRO, FOLD folds the sum and PHASE modulates oscillator 1's phase.

All four outputs support up to 16 channels. The first SYNC/TRIG channel drives the shared sequencer. **9 - Display** controls brightness, intro and scope or spectrum for the first MAIN channel. Return to Text to see settings.

Presets loads sounds directly. A fresh instance has factory sounds at slots 1–64 and 129–320, and user slots at 65–128 and 321–384. Manage presets supports names of up to eight ASCII characters, favorites and JSON bank exchange. Export a backup before importing or resetting slots. Smart randomize preserves tuning and sync.

Wavetables loads a WAV into OSC 1. Choose a single cycle or 256, 512, 1024, 2048 or 4096 samples per frame. Use mono or stereo PCM16/24/32 or float32. Each import replaces the shared Custom table for both oscillators. Patches retain this table, JSON banks omit it. Export OSC 1 separately as eight 512-sample frames in PCM16.

## FX: reverb (2.0.4)

Menu 12 offers Classic, Clean, Ambient, Room, Hall and Shimmer. FX + encoder adjusts wet mix. Room, Hall and Shimmer offer Size, Decay, Damping and Pre-delay (0-200 ms). Reverb is mono per polyphonic MAIN voice and follows PERC. Menu 6 → 1 - Browse / Search → FX factory sounds includes 12 additional FX factory sounds; they do not overwrite any memory. Save them to a slot if desired. Existing echo fields and control IDs are preserved.
