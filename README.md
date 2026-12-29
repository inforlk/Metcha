# Metcha - Modules for VCV Rack 2

**Version 2.0.3 · GPL-3.0-or-later**

[VCV Library](https://library.vcvrack.com/Metcha) · [Downloads](https://github.com/inforlk/Metcha/releases) · [English manuals](docs/INDEX.md) · [Manuales en español](docs/INDEX.es.md) · [Changelog](CHANGELOG.md)

Three modules in one plugin, with matching Pure, Mono and Grid panel themes.

| Gemina · 28 HP | Quaterna · 32 HP | Bina · 16 HP |
| :---: | :---: | :---: |
| <img src="res/preview.png" alt="Gemina Pure panel" height="250"> | <img src="res/Quaterna/preview.png" alt="Quaterna Pure panel" height="250"> | <img src="res/Bina/preview.png" alt="Bina Pure panel" height="250"> |
| Dual wavetable oscillator | Four graphical LFOs | Two graphical LFOs |
| [Overview](docs/GEMINA.md) | [Overview](docs/Quaterna/OVERVIEW.md) | [Overview](docs/Bina/OVERVIEW.md) |

## Modules

- **Gemina** combines two wavetable oscillators with 16 JOIN modes, up to 16 polyphonic channels, 96 chord voicings and 384 preset memories.
- **Quaterna** provides four independently editable graphical LFOs with drawable curves, presets, clock sync, trigger and one-shot modes.
- **Bina** provides two graphical LFOs with the same curve editing and modulation workflow in a smaller panel.

## Installation

Version 2.0.3 is available on GitHub for manual installation. It improves Gemina’s echo (Classic, Clean, Ambient and optional clock timing) and consolidates documentation. For automatic updates, use the [VCV Library](https://library.vcvrack.com/Metcha), which may have an earlier version until its next update.

1. Download one installer for your platform.
2. In VCV Rack, select **Help → Open user folder**, then close Rack.
3. Put the package into the corresponding `plugins-<os>-<cpu>` directory and restart Rack.
4. Search for **Metcha** in the module browser; all three modules are included.

| Platform | Package |
| --- | --- |
| Windows x64 | `Metcha-2.0.3-win-x64.vcvplugin` |
| Linux x64 | `Metcha-2.0.3-lin-x64.vcvplugin` |
| macOS Intel | `Metcha-2.0.3-mac-x64.vcvplugin` |
| macOS Apple Silicon | `Metcha-2.0.3-mac-arm64.vcvplugin` |

If you installed standalone Quaterna or Bina, back up your patches and remove their standalone plugin folders (`MetchaQuaterna` and `MetchaBina`) while Rack is closed to avoid duplicate entries. The standalone plugin identifiers differ from the collection's `Metcha` identifier; older patches using those identifiers require migration. All module identifiers and control IDs are unchanged from 2.0.2. Gemina 2.0.1 and earlier patches may need controls and cables reassigned due to the prior panel-ID reordering. See [Gemina's panel IDs](docs/PANEL_IDS.md).

## Manuals and example patches

| Module | English | Español | Patch |
| --- | --- | --- | --- |
| Gemina | [Manual](docs/MANUAL.md) | [Manual](docs/MANUAL.es.md) | [Gemina Basic.vcv](patches/Gemina%20Basic.vcv) |
| Quaterna | [Manual](docs/Quaterna/MANUAL.md) | [Manual](docs/Quaterna/MANUAL.es.md) | [Quaterna Basic.vcv](patches/Quaterna%20Basic.vcv) |
| Bina | [Manual](docs/Bina/MANUAL.md) | [Manual](docs/Bina/MANUAL.es.md) | [Bina Basic.vcv](patches/Bina%20Basic.vcv) |

## Audio examples

[Gemina](demos/Gemina/) · [Quaterna](demos/Quaterna/) · [Bina](demos/Bina/)

## Development

One plugin manifest, separate module engines and isolated panel resources. With the VCV Rack SDK, run `make` and `make dist`. Run `make test` for engine and example-patch checks; `make test-rack` for Rack SDK integration. All three modules and their documentation and demos are maintained in this repository.

[License](LICENSE)
