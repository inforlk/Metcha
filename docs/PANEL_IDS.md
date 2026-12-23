# GEMINA 2.0.2 — Panel identifiers

Numeric IDs follow physical reading order, left to right and top to bottom within each Rack ID category. The custom PRESET encoder has no Rack parameter ID. Preset-bank serialization order is independent of panel IDs.

**Compatibility:** 2.0.2 changes parameter and input IDs; earlier patches may require manual reassignment. The bundled example has been migrated. Plugin slug: Metcha; module slug: Gemina.

## Param IDs

| ID | Symbol |
|---:|---|
| 0 | `TABLE_PARAM` |
| 1 | `SYNC_PARAM` |
| 2 | `JOIN_PARAM` |
| 3 | `TILT_PARAM` |
| 4 | `AUX_PARAM` |
| 5 | `CYCLE_PARAM` |
| 6 | `ECHO_PARAM` |
| 7 | `DETUNE_PARAM` |
| 8 | `PITCH_PARAM` |
| 9 | `FINE_PARAM` |
| 10 | `SHAPE1_PARAM` |
| 11 | `SHAPE2_PARAM` |
| 12 | `FOLD_PARAM` |
| 13 | `FM2_TO_1_PARAM` |
| 14 | `RATIO_PARAM` |
| 15 | `MACRO_PARAM` |
| 16 | `CHORD_PARAM` |
| 17 | `PERC_PARAM` |
| 18 | `LFO_PARAM` |
| 19 | `SYNC1_PARAM` |
| 20 | `QUANT_PARAM` |
| 21 | `SHAPE1_ATT_PARAM` |
| 22 | `SHAPE2_ATT_PARAM` |
| 23 | `FM2_TO_1_ATT_PARAM` |
| 24 | `FM_ATT_PARAM` |
| 25 | `FOLD_CV_ATT_PARAM` |
| 26 | `AUX_ATT_PARAM` |
| 27 | `RATIO_ATT_PARAM` |
| 28 | `MACRO_ATT_PARAM` |

## Input IDs

| ID | Symbol |
|---:|---|
| 0 | `VOCT1_INPUT` |
| 1 | `SYNC_TRIG_INPUT` |
| 2 | `SHAPE1_INPUT` |
| 3 | `SHAPE2_INPUT` |
| 4 | `FM2_TO_1_INPUT` |
| 5 | `VOCT2_INPUT` |
| 6 | `FM_INPUT` |
| 7 | `FOLD_CV_INPUT` |
| 8 | `FOLD_IN_INPUT` |
| 9 | `AUX_INPUT` |
| 10 | `RATIO_INPUT` |
| 11 | `MACRO_INPUT` |

## Output IDs

| ID | Symbol |
|---:|---|
| 0 | `MAIN_OUTPUT` |
| 1 | `OSC2_OUTPUT` |
| 2 | `PULSE_OUTPUT` |
| 3 | `FOLD_OUTPUT` |

## Light IDs

| ID | Symbol |
|---:|---|
| 0 | `PRESET_LIGHT` |
| 1 | `CHORD_LIGHT` |
| 2 | `PERC_LIGHT` |
| 3 | `LFO1_LIGHT` |
| 4 | `LFO2_LIGHT` |
| 5 | `SYNC1_LIGHT` |
| 6 | `QUANT_LIGHT` |
| 7 | `MAIN_LIGHT` |
| 8 | `PULSE_LIGHT` |
