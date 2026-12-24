# Metcha — Bina

**Two graphical LFOs for VCV Rack 2 · Version 2.0.2 (collection) · GPL-3.0-or-later**

[Download](https://github.com/inforlk/Metcha-Gemina/releases) · [English manual](MANUAL.md) · [Manual en español](MANUAL.es.md) · [Factory shapes](PRESETS.csv) · [Example patch](../../patches/Bina%20Basic.vcv)

![Metcha Bina Pure panel — rendered preview](../../res/Bina/preview.png)

Bina is a 16 HP modulator with two independent LFOs whose curves you draw with the mouse. Both stay on screen at once, each with its own speed, trigger mode and CV inputs. It is the half-width version of [Quaterna](https://github.com/inforlk/Metcha-Quaterna), with the same functions, and shares its look with [Gemina](https://github.com/inforlk/Metcha-Gemina).

## Features

| Curves | Modulation |
|---|---|
| Points and bendable segments: curve, S or parabola | 0.0078 to 128 Hz, or clock sync from 8 bars to 1/32 |
| 31 factory shapes: waves, parabolas, rhythms and steps | FREE, TRIG and ONE (one-shot envelope) modes |
| Your own curves, saved for every patch | RATE, PHASE, RISE, SMOOTH and DEPTH, all with CV |
| Step painting, snap to grid, flip, copy and paste | Two outputs, polyphonic output, mix and end-of-cycle pulses |
| Undo and redo | Bypass per LFO, 0-10 V or ±5 V range |

## Three panel themes

![Pure, Mono and Grid panel renders](../../res/Bina/themes.png)

- **Pure:** matte graphite, white screens and indicators. Default.
- **Mono:** ivory panel and warm screens/indicators.
- **Grid:** dark panel with horizontal separators and teal indicators.

Right-click the panel to choose the theme.

## Getting started

1. Download the package for your system from [Releases](https://github.com/inforlk/Metcha-Gemina/releases).
2. In VCV Rack, select **Help → Open user folder**, close Rack, and put the `.vcvplugin` file in the corresponding `plugins-<os>-<cpu>` folder.
3. Restart Rack. Search for **Bina** by **Metcha** in the module browser.
4. Connect **OUT 1** to any CV input and drag the points on the first screen.
5. Click **SHAPE** to choose a shape, or drag it up or down to step through them.

| Platform | Package |
|---|---|
| Windows x64 | `Metcha-2.0.2-win-x64.vcvplugin` |
| Linux x64 | `Metcha-2.0.2-lin-x64.vcvplugin` |
| macOS Intel | `Metcha-2.0.2-mac-x64.vcvplugin` |
| macOS Apple Silicon | `Metcha-2.0.2-mac-arm64.vcvplugin` |

## Controls and menu

| On the screen | Function |
|---|---|
| Drag a point / a small circle | Move the point / bend the segment |
| Double-click | Add or delete a point |
| Shift + drag | Paint steps |
| Ctrl while dragging | Snap to the grid |
| Click the number | Turn that LFO on or off |
| Drag the header texts | Change speed, mode, range, grid or shape |
| Right click | Segment type, shapes, copy and paste |

Each knob has its CV input below it. The two bottom rows hold the remaining inputs and, in their box, the outputs. The module menu holds the theme, clock pulse type, internal tempo and snap to grid. See the [English manual](MANUAL.md) or [manual en español](MANUAL.es.md) for all functions.

## Audio examples

These use Bina's own engine to modulate the filter or pitch, and the volume, of a plain saw wave. You can also download the [example patch](../../patches/Bina%20Basic.vcv) and open it with Rack's **File → Open**; it uses the VCV Fundamental modules.

- [Double pluck](https://github.com/inforlk/Metcha-Bina/blob/main/demos/1-double-pluck.wav)
- [Zigzag steps](https://github.com/inforlk/Metcha-Bina/blob/main/demos/2-zigzag-steps.wav)
- [Bounce](https://github.com/inforlk/Metcha-Bina/blob/main/demos/3-bounce.wav)
- [Trance gate](https://github.com/inforlk/Metcha-Bina/blob/main/demos/4-trance-gate.wav)
- [Sidechain](https://github.com/inforlk/Metcha-Bina/blob/main/demos/5-sidechain.wav)

## Build and tests

Download the matching [VCV Rack SDK](https://vcvrack.com/manual/Building#Building-Rack-plugins), install the platform build tools and run:

```sh
export RACK_DIR=/path/to/Rack-SDK
make
make dist
```

`make test` checks the engine and the example patch without Rack. On Linux, `make test-rack RACK_DIR=/path/to/Rack-SDK` checks the module and patch loading. `make demo` generates the audio examples. The panel-generation scripts are in [tools](tools/), and the control IDs are listed in [PANEL_IDS.md](PANEL_IDS.md).

GitHub Actions runs tests and builds Windows, Linux and both macOS architectures. A new matching version tag triggers the release workflow; published packages are never overwritten.

## License and credits

Metcha Bina is open-source software by Pablo (Metcha), distributed under [GPL-3.0-or-later](../../LICENSE). See the changelog: [English](CHANGELOG.md) · [Español](CHANGELOG.es.md).

VCV Rack is a separate application. This repository is the independent source and release channel for Metcha Bina.
