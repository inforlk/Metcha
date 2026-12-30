# Metcha - Changelog

[Español](docs/CHANGELOG.es.md)

## 2.0.4 (private draft)

- Plexa: independent drawable curves and depths for all four targets of every effect in each slot; simultaneous modulation, patch persistence and legacy migration. Drag effect names horizontally to insert them anywhere in the chain, moving settings, path, curve banks and sequencer rows together with undo/redo. Existing IDs and panel artwork unchanged.

- Added Plexa to the Metcha collection: a 28 HP stereo multi-effect with six slots, two interwoven paths, twelve effects plus external insert, drawable curves and a 32-step sequencer. Preserved Plexa control IDs and panel themes; migrated the bundled patch to Metcha/Plexa.

- Gemina: reorganized the preset menu into eight numbered sections, with separate browsing, alphabetical categories, favorites, recent sounds, preview, random selection, management and INIT. Factory reset is in Manage presets; all preset data and behavior are preserved.
- Gemina: FX replaces the ECHO panel label on all three themes, retaining existing control IDs and delay modes.
- Added Room, Hall and Shimmer reverb with mix, size, decay, damping and pre-delay. Added 12 separate FX factory sounds without replacing existing memories.
- Quaterna/Bina: added phase spread, copy rate/shape, reset phases, per-curve Ping Pong, adjustable Smart Randomize and four Motion curves.
- Added eight local module preset slots per module type, JSON preset import/export and a shared user-curve store with legacy read migration.
- CI: skip documentation-only pushes/PRs; use platform-matching macOS runners and retain the release guard.
- Updated previews, manuals and demo patch metadata; unchanged cable/control IDs.
- Optimized reverse curve segment lookup and cached fixed reverb delay taps. DSP sample comparisons preserve the candidate output.

## 2.0.3

- Standardized the documentation by replacing em dashes with short hyphens across all manuals and related text.
- Gemina: added Classic (original sound), Clean (single-tap), and Ambient (three-tap) ECHO modes in menu 12. Clean and Ambient offer independent feedback (0–95%), a damped feedback path and audible tails after PERC.
- Optional external clock timing over SYNC/TRIG, with multipliers from 1/4 to 4, OSC 2 fallback and the existing eight-second delay limit.
- Reused the existing per-voice echo buffer, with smoothed mix/feedback and no additional audio-thread allocation. Echo options persist in presets and patches, with old data defaulting to Classic and OSC 2 timing.
- Preserved panel artwork, parameter/input/output IDs, module slugs, factory sound data and the Quaterna/Bina engines; patches from 2.0.2 remain compatible.
- Consolidated all 24 original WAV demos in module-specific folders; updated documentation links and `make demo` to render all three modules.
- Corrected the Gemina changelog link, panel generation tool links, and references to former standalone repositories. Updated the collection README title, documentation version references and package names.
- Updated example patch version metadata, retaining the existing settings and cable routing.

## 2.0.2

- Unified Gemina, Quaterna (four graphical LFOs) and Bina (two graphical LFOs) in one Metcha plugin, with one installer per platform. Preserved all three engines, panel themes and original module control IDs.
- Added separate manuals and updated Quaterna and Bina example patches to use the Metcha plugin slug. Standalone patches referencing MetchaQuaterna or MetchaBina require migration; Gemina 2.0.2 patches are unchanged.
- Added engine, example-patch and linked-plugin registration checks for the complete collection.
- Cleaned up C++ formatting in the interface, preset handling, menu exchange and preferences; clarified the search loop and explicitly handled non-button parameters in the button dispatcher; clarified bounded copying of eight-character A/B preset names. No changes to DSP, panel, preset data or control identifiers.
- Added reversible audible preset preview: browse with the encoder, keep with LOAD or cancel by pressing the encoder. STEP and MORPH pause during preview; patch saves retain the original sound unless the preview is accepted.
- Added the eight most recently loaded presets, per module, excluding automatic STEP and unaccepted previews.
- Added adjustable Smart randomize intensity (25/50/75/100%); continuous values move proportionally and discrete modes switch probabilistically. Expanded the scope of the existing locks.
- Added per-slot overwrite protection (panel SAVE, menu SAVE, bank import and factory reset). Optional lock metadata is compatible with older banks.
- Added descriptive Rack control tooltips with an optional toggle in 9 - Display (enabled by default, stored per module in the patch). Native control names and values remain visible when descriptions are disabled. No changes to panel artwork, control IDs or synthesis.

- Enhanced the contextual LCD with value bars, a modified-sound marker and a temporary A/B comparison screen; shape waveform and MACRO targets remain available.
- Added filtered random preset selection (factory, favorites, category and search results), with no immediate repetition when alternatives exist.
- Added non-destructive INIT and an explicit new A/B comparison action, retaining Undo/Redo. Browsing, loading and saving now track the loaded preset separately from the selected slot. No preset-bank format, panel or DSP changes were needed for these usability improvements.

- Swapped the V/OCT 2 input with the FM 2>1 CV input and its attenuator in all three panel themes.
- Swapped the MACRO and RATIO CV inputs together with their attenuators in Pure, Mono and Grid.
- Updated the panel previews; main knob positions and the sound engine are unchanged.
- Renamed and renumbered internal controls, CV inputs and LEDs in panel reading order; explicit preset and button mappings preserve their behavior. The bundled Gemina Basic patch was regenerated for 2.0.2 with all three Gemina instances, original settings and cable routing verified against current IDs. The Audio module now uses the default audio device instead of a fixed ASIO device. Older patches may load with incorrect control settings or cable routing. Plugin and module slugs remain unchanged.

## 2.0.1

- Centered the middle-row buttons and LED indicators across Pure, Mono and Grid.
- Renamed the trigger input label to SYNC/TRIG and refined the preset encoder indicator across all three themes.
- Startup animation runs only when inserting a new module, not when restoring a saved patch.
- Optimized wavetable bank selection, retaining the existing quality modes and audio behavior.
- Preset management and WAV operations now exchange data with the audio engine without blocking sample processing; STEP triggers continue to be processed during menu operations.
- Cached unchanged tuning calculations without approximating pitch; streamlined echo ring indexing and the woven JOIN bit operation.
- Guarded factory wavetable initialization against concurrent first use.
- The quick-access menu now displays the actual plugin version automatically.
- Updated the bundled Gemina Basic example patch, panel previews, README and both manuals.
- Kept the Metcha plugin and Gemina module identifiers unchanged for compatibility with 2.0.0 patches.

## 2.0.0

- Minimalist Pure, Mono and Grid panel themes, synchronized LCD and indicators.
- 128 wavetable banks (1,024 waves), 16 JOIN modes, 96 chord types and up to 16 polyphonic channels.
- Contextual display with a numbered menu, waveform previews, oscilloscope and spectrum.
- 256 factory sounds and 128 user slots; search, categories, favorites, rename and bank import/export.
- Through-zero FM, chords, percussion, echo, vocoder, fold and LFO modes.
- Smart randomize with parameter locks, quick Undo/Redo and A/B comparison.
- Custom WAV import/export and three audio quality modes.
- Refined control and label spacing on all three themes; CV attenuators consistently placed to the left of their jacks, SHAPE 2 above AUX, and larger GEMINA title.
- VCV Library identifiers: plugin Metcha, module Gemina (old development patch identifiers are not compatible).
