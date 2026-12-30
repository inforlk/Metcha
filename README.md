# Metcha - Modules for VCV Rack 2

**Version 2.0.4 · GPL-3.0-or-later**

[VCV Library](https://library.vcvrack.com/Metcha) · [Downloads](https://github.com/inforlk/Metcha/releases) · [English manuals](docs/INDEX.md) · [Manuales en español](docs/INDEX.es.md) · [Changelog](CHANGELOG.md)

Four modules in one plugin, with matching Pure, Mono and Grid panel themes.

| Gemina · 28 HP | Quaterna · 32 HP | Bina · 16 HP | Plexa · 28 HP |
| :---: | :---: | :---: | :---: |
| <img src="res/preview.png" alt="Gemina Pure panel" height="250"> | <img src="res/Quaterna/preview.png" alt="Quaterna Pure panel" height="250"> | <img src="res/Bina/preview.png" alt="Bina Pure panel" height="250"> | <img src="res/Plexa/preview.png" alt="Plexa Pure panel" height="250"> |
| Dual wavetable oscillator | Four graphical LFOs | Two graphical LFOs | Stereo multi-effect |
| [Overview](docs/GEMINA.md) | [Overview](docs/Quaterna/OVERVIEW.md) | [Overview](docs/Bina/OVERVIEW.md) | [Overview](docs/Plexa/OVERVIEW.md) |

## Modules

- **Gemina** combines two wavetable oscillators with 16 JOIN modes, up to 16 polyphonic channels, 96 chord voicings and 384 preset memories.
- **Quaterna** provides four independently editable graphical LFOs with drawable curves, presets, clock sync, trigger and one-shot modes.
- **Bina** provides two graphical LFOs with the same curve editing and modulation workflow in a smaller panel.
- **Plexa** is a 28 HP stereo multi-effect with six slots, two interwoven paths, twelve effects and an external insert, four independent drawable modulation curves per effect and slot, drag-and-drop effect ordering and a 32-step sequencer.

## Installation

Version 2.0.4 is available on GitHub for manual installation. Gemina adds Room, Hall and Shimmer FX; Quaterna and Bina add new modulation tools, and Plexa joins the collection. The [VCV Library](https://library.vcvrack.com/Metcha) may offer an earlier version until its next update.

1. Download one installer for your platform.
2. In VCV Rack, select **Help → Open user folder**, then close Rack.
3. Put the package into the corresponding `plugins-<os>-<cpu>` directory and restart Rack.
4. Search for **Metcha** in the module browser; all four modules are included.

| Platform | Package |
| --- | --- |
| Windows x64 | [Metcha-2.0.4-win-x64.vcvplugin](https://github.com/inforlk/Metcha/releases/download/v2.0.4/Metcha-2.0.4-win-x64.vcvplugin) |
| Linux x64 | [Metcha-2.0.4-lin-x64.vcvplugin](https://github.com/inforlk/Metcha/releases/download/v2.0.4/Metcha-2.0.4-lin-x64.vcvplugin) |
| macOS Intel | [Metcha-2.0.4-mac-x64.vcvplugin](https://github.com/inforlk/Metcha/releases/download/v2.0.4/Metcha-2.0.4-mac-x64.vcvplugin) |
| macOS Apple Silicon | [Metcha-2.0.4-mac-arm64.vcvplugin](https://github.com/inforlk/Metcha/releases/download/v2.0.4/Metcha-2.0.4-mac-arm64.vcvplugin) |

Existing Gemina, Quaterna and Bina module identifiers and control IDs are unchanged from 2.0.2. Plexa retains its panel control IDs and migrates previously saved single-curve data. Gemina 2.0.1 and earlier patches may need controls and cables reassigned due to the prior panel-ID reordering. See [Gemina's panel IDs](docs/PANEL_IDS.md).

## Manuals and example patches

| Module | English | Español | Patch |
| --- | --- | --- | --- |
| Gemina | [Manual](docs/MANUAL.md) | [Manual](docs/MANUAL.es.md) | [Gemina Basic.vcv](patches/Gemina%20Basic.vcv) |
| Quaterna | [Manual](docs/Quaterna/MANUAL.md) | [Manual](docs/Quaterna/MANUAL.es.md) | [Quaterna Basic.vcv](patches/Quaterna%20Basic.vcv) |
| Bina | [Manual](docs/Bina/MANUAL.md) | [Manual](docs/Bina/MANUAL.es.md) | [Bina Basic.vcv](patches/Bina%20Basic.vcv) |
| Plexa | [Manual](docs/Plexa/MANUAL.md) | [Manual](docs/Plexa/MANUAL.es.md) | [Plexa Basic.vcv](patches/Plexa%20Basic.vcv) |

## Audio examples

[Gemina](demos/Gemina/) · [Quaterna](demos/Quaterna/) · [Bina](demos/Bina/) · [Plexa](demos/Plexa/)

## Development

One plugin manifest, separate module engines and isolated panel resources. With the VCV Rack SDK, run `make` and `make dist`. Run `make test` for engine and example-patch checks; `make test-rack` for Rack SDK integration. All four modules and their documentation and demos are maintained in this repository.

[License](LICENSE)
