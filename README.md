# NitroTron3

<p align="center">
  <img src="docs/assets/NitroTron3.jpg" alt="NitroTron3 — illustration of the pedal" width="300">
</p>

A DIY digital effects pedal for bass and guitar built on the [Electro-Smith Daisy Seed](https://electro-smith.com/products/daisy-seed) and [Cleveland Music Co. Hothouse DSP kit](https://shop.clevelandmusicco.com/products/hothouse-digital-signal-processing-platform-kit). Licensed under [GPL v3](LICENSE).

NitroTron3 is a project of [Nitro Mahalia](https://nitromahalia.net). This pedal packages several of their signature bass-through-synth sounds into a single unit and more: six distinct modules, each doing something not easily found in off-the-shelf pedals. Three of them are loaded at a time, chosen in a browser editor. Voiced for bass, with a guitar setting.

**[Editor](https://tronstoner.github.io/NitroTron3/editor/)** · **[Manual (PDF)](docs/manual/USER_MANUAL.pdf)** · **[Installing](INSTALL.md)** · **[Notes for testers](docs/BETA_TESTING.md)** · **[Changelog](CHANGELOG.md)**

The current version is 1.0 beta. The last stable version is [0.5.1](https://github.com/tronstoner/NitroTron3/tree/v0.5.1), with three modes and 24 presets.

## Modules

- **BORDUN.** A second voice bound to the instrument: sometimes a shadow, sometimes a fixed point.
- **SPRAWL.** A granular delay and texture system for sounds that refuse to stay where they were played.
- **SCHISM.** A signal divided, damaged, and rebuilt: drive first, then filter.
- **ARMITAGE.** A polyphonic synth voice without pitch tracking.
- **MNEMONIC.** A tap-tempo delay in the tradition of the Electro-Harmonix Memory Man and Deluxe Memory Boy.
- **VESTIGE.** An automatic looper and freeze.

## Editor

<p align="center">
  <a href="https://tronstoner.github.io/NitroTron3/editor/"><img src="docs/manual/assets/editor.png" alt="The editor: the pedal with its controls, the three loaded modules, and the presets" width="700"></a>
</p>

Choose modules, edit sounds on the connected pedal, save presets and backups, install updates. Connecting a pedal requires Chrome, Edge, or Opera on a computer. Without a pedal, the editor works in any browser.

## Hardware

- [Daisy Seed 65 MB](https://electro-smith.com/products/daisy-seed) (STM32H750, 480 MHz Cortex-M7, 32-bit float, 48 kHz audio; 64 MB QSPI flash variant)
- [Hothouse DSP Pedal Kit](https://shop.clevelandmusicco.com/products/hothouse-digital-signal-processing-platform-kit) (6 knobs, 3x 3-position toggles, 2 footswitches, LED, true-bypass relay, enclosure)

## Building

```sh
git clone --recurse-submodules https://github.com/tronstoner/NitroTron3.git
cd NitroTron3
make -C lib/HothouseExamples/libDaisy     # once
make -C lib/HothouseExamples/DaisySP      # once
make PEDAL=unified
make PEDAL=unified program-dfu            # hold both footswitches for 2 seconds first
```

The firmware is in `pedals/unified/`, the editor in `app/`. Documentation for developers starts with [`docs/PROJECT.md`](docs/PROJECT.md).

## Acknowledgments

- **Steven Schulteis** — the 84 frequency bands of ARMITAGE (`pedals/nitrolab/modules/armitage_bands.h`) are adapted from his excellent [terrarium-poly-octave](https://github.com/schult/terrarium-poly-octave) (MIT), the closest public analysis-based recreation of the EHX POG. Thank you!
- **Étienne Thuillier** — the underlying ERB-PS2 phase-scaling algorithm ([*Real-Time Polyphonic Octave Doubling for the Guitar*](https://core.ac.uk/download/pdf/80719011.pdf)).
- **Émilie Gillet / Mutable Instruments** — the Clouds reverb (`src/core/blocks/clouds/`, MIT) in SPRAWL.
- **Fredrik Lyxzén / [Parasit Studio](https://parasitstudio.com/)** — the PLL in SCHISM and MNEMONIC is inspired by his [Ray Gun Youth](https://parasitstudio.com/pedals/raygunyouth/), the octave-fuzz of firmware 0.5 by his [Eagle Claw](https://parasitstudio.com/pedals/eagleclaw/). Great DIY circuits — go build one.
- **Cleveland Music Co.** (Hothouse) and **Electro-Smith** (Daisy Seed, libDaisy, DaisySP) — the platform this pedal exists on.

## Trademarks

All product names, trademarks, and registered trademarks are property of their respective owners. References are for descriptive and educational purposes only — this project is not affiliated with or endorsed by any mentioned company.
