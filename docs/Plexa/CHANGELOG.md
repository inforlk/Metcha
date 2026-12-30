# Metcha Plexa - Changelog

[Español](CHANGELOG.es.md)

## 2.0.4

- Plexa: independent drawable curves and depths for all four targets of every effect in each slot; simultaneous modulation, patch persistence and legacy migration. Drag effect names horizontally to insert them anywhere in the chain, moving settings, path, curve banks and sequencer rows together with undo/redo. Existing IDs and panel artwork unchanged.

- Integrated into the Metcha 2.0.4 collection (plugin slug Metcha, module slug Plexa). Preserved all panel IDs and DSP; updated example patch and documentation.

## 2.0.0

- First version: stereo multi-effect in 28 HP with six slots on two interwoven paths, A and B.
- 12 effects: filter, formant, comb, drive, crush, phaser, chorus, pitch, delay, reverb, stutter and amp, plus an external insert.
- One drawable curve per slot, with 31 factory shapes and your own saved curves.
- 32-step sequencer with probability on every step, swing, variations and lock.
- CV and gate inputs per slot, polyphonic curve output, dry/wet with CV.
- Screen values change by dragging them up or down.
- Low CPU use: around 0.6% of a core with the factory settings (engine, 48 kHz).
- Pure, Mono and Grid themes, matching Gemina, Quaterna and Bina.
- The SCENE input is reserved for a later version and does nothing yet.
- Plugin slug MetchaPlexa, module slug Plexa.
