# Metcha - Plexa

**Six-slot multi-effect for VCV Rack 2 · Version 2.0.4 · GPL-3.0-or-later**

[Download](https://github.com/inforlk/Metcha/releases) · [English manual](MANUAL.md) · [Manual en español](MANUAL.es.md) · [Example patch](../../patches/Plexa%20Basic.vcv) · [Changelog](CHANGELOG.md)

![Metcha Plexa in VCV Rack, Pure theme](../../res/Plexa/preview.png)

Plexa is a 28 HP stereo multi-effect. Six slots sit on two paths that can run straight, cross or mix between one slot and the next. Every slot has four independent drawable curves and its own row in a 32-step sequencer. It shares its look with [Gemina](../GEMINA.md), [Quaterna](../Quaterna/OVERVIEW.md) and [Bina](../Bina/OVERVIEW.md).

## Features

| Sound | Movement |
|---|---|
| Filter, formant, comb, drive, crush, phaser, chorus, pitch, delay, reverb, stutter and amp | Four independent curves per effect and slot, drawn with the mouse, with 31 factory shapes |
| External insert: send any slot to other modules and back | 32 steps with probability, swing and variations |
| Paths A and B: straight, crossed or mixed after every slot | Curves follow the clock, the steps or run free in Hz |
| Balance A/B, dry/wet per slot and overall | CV and GATE per slot, polyphonic output of the six selected curves |

## Three panel themes

![Pure, Mono and Grid themes in VCV Rack](../../res/Plexa/themes.png)

Right-click the panel to choose **Pure** (graphite, default), **Mono** (ivory) or **Grid** (dark teal).

## Getting started

1. Download the package for your system from [Releases](https://github.com/inforlk/Metcha/releases).
2. In VCV Rack, select **Help → Open user folder**, close Rack, and put the `.vcvplugin` file for your system in the `plugins-<os>-<cpu>` folder.
3. Restart Rack and search for **Plexa** by **Metcha**.
4. Connect a sound to **IN L** (and **IN R**) and take it from **OUT L / R**. The factory settings already play.
5. Press an effect name and drag up or down to change it; drag horizontally to reorder the chain. Click a slot number to turn it off.
6. Connect your clock to **CLOCK**, one pulse per quarter note.

## Mouse

| On the screen | Function |
|---|---|
| Drag a value up or down | Changes it (Ctrl: fine) |
| Click a slot number | Turns it on or off |
| Drag a slot number | Path A, both or B |
| Click between two slots | Straight, cross or mix |
| Click or paint steps; drag one up or down | Pattern; probability |
| Double-click the curve | Adds or deletes a point |
| Right click | Menu of what is under the mouse |

## Audio examples

A synthetic beat through Plexa's own engine:

- [Dry beat](../../demos/Plexa/0-dry-beat.wav)
- [Factory braid](../../demos/Plexa/1-factory-braid.wav)
- [Stutter and pitch](../../demos/Plexa/2-stutter-and-pitch.wav)
- [Vowels and pump](../../demos/Plexa/3-vowels-and-pump.wav)

## Build and tests

```sh
export RACK_DIR=/path/to/Rack-SDK
make dist
```

`make test` checks the engine and the example patch without Rack. On Linux, `make test-rack` checks the module and `make bench-plexa` measures its CPU use. `make demo` generates the audio examples. Control IDs are listed in [PANEL_IDS.md](PANEL_IDS.md).

Plexa is included with Gemina, Quaterna and Bina in the shared Metcha 2.0.4 plugin. One installer per platform contains all four modules.

## License

Metcha Plexa is open-source software by Pablo (Metcha), distributed under [GPL-3.0-or-later](../../LICENSE). VCV Rack is a separate application.
