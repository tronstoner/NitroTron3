# NitroTron3

<p align="center">
  <img src="docs/assets/NitroTron3.jpg" alt="NitroTron3 — illustration of the pedal" width="300">
</p>

A DIY digital effects pedal for bass and guitar built on the [Electro-Smith Daisy Seed](https://electro-smith.com/products/daisy-seed) and [Cleveland Music Co. Hothouse DSP kit](https://shop.clevelandmusicco.com/products/hothouse-digital-signal-processing-platform-kit). Licensed under [GPL v3](LICENSE).

NitroTron3 is a project of [Nitro Mahalia](https://nitromahalia.net). This pedal packages several of their signature bass-through-synth sounds into a single unit and more: six distinct modules, each doing something not easily found in off-the-shelf pedals. Three of them are loaded at a time, chosen in a browser editor. Voiced for bass, with a guitar setting.

**[Editor](https://tronstoner.github.io/NitroTron3/editor/)** · **[Manual (PDF)](docs/manual/USER_MANUAL.pdf)** · **[Installing](INSTALL.md)** · **[Notes for testers](docs/BETA_TESTING.md)** · **[Changelog](CHANGELOG.md)**

The current version is 1.0 beta. The last stable version is [0.5.1](https://github.com/tronstoner/NitroTron3/tree/v0.5.1), with three modes and 24 presets.

## Modules

**BORDUN.** A second voice bound to the instrument: sometimes a shadow, sometimes a fixed point. Inspired by a specific use of the Moog Moogerfooger FreqBox MF-107, BORDUN places an envelope-gated oscillator beside the dry signal, without forcing it into conventional synth behaviour. It can follow the played pitch, lock notes into a chosen octave, or hold a drone while the instrument moves around it. Use it for clean intervals, fifths and octaves, detuned bodies, unstable chords, or FM rupture. Before overdrive or fuzz, both voices fuse into a single larger sound.

**SPRAWL.** A granular delay and texture system for sounds that refuse to stay where they were played. An 8-second rolling buffer is cut into grains that can drift, reverse, scatter, repeat, stretch, and lose their original pitch. The texture stages add crush, fold, bucket-brigade failure, worn tape, or ring modulation, on the grains or on the live input. Feedback turns fragments into clouds; frequency shifting inside the loop makes each return less related to the source until the material spreads beyond recognition.

**SCHISM.** A signal divided, damaged, and rebuilt: drive first, then filter. Wavefolding, harmonic shaping, a PLL after the Parasit Studio Ray Gun Youth, and a pitch-tracked synth voice feed a Moog-style ladder, formant filter, or phaser. The filters range from movement and emphasis to resonance and controlled self-oscillation. SCHISM is equally suited to precise harmonic construction and the point where the sound starts to come apart. The phaser is provisional and may be replaced in a future firmware release.

**ARMITAGE.** A polyphonic synth voice without pitch tracking. The input is split into 84 frequency bands, and each band drives its own oscillator: FM, wavetables, or the harmonics of the instrument itself. Chords, bends, and noise are followed without note detection. The touch envelope stays with the string over the whole note, so muting it softly is part of the playing.

**MNEMONIC.** A tap-tempo delay in the tradition of the Electro-Harmonix Memory Man and Deluxe Memory Boy. Changing the delay time bends the pitch. Saturation, filtering, and wear sit inside the feedback loop: the longer it rings, the further the sound ages. Two delay lines can interlock into one rhythm; loop, freeze, and spin-up are under the foot.

**VESTIGE.** An automatic looper and freeze. It records each phrase as it is played and keeps what is left of it: one loop, two loops that drift against each other, or a frozen fragment. Rhythms from traditional timelines, slow decay, playback errors, or a shutter take the loops apart again.

All controls of each module are described in the [manual](docs/manual/USER_MANUAL.md).

## Editor

<p align="center">
  <a href="https://tronstoner.github.io/NitroTron3/editor/"><img src="docs/manual/assets/editor.png" alt="The editor: the pedal with its controls, the three loaded modules, and the presets" width="700"></a>
</p>

- Choose the three modules
- Look up what each control does
- Edit sounds on the connected pedal, with undo
- Save presets and backups
- Set bass or guitar and the input sensitivity
- Install updates

Connecting a pedal requires Chrome, Edge, or Opera on a computer. Without a pedal, the editor works in any browser.

## Presets

Every module has three presets. Changes to preset 0 are stored automatically. Presets 1 and 2 are saved and loaded with both footswitches or in the editor.

## Get the firmware

**1.0 beta:** install it with the [editor](https://tronstoner.github.io/NitroTron3/editor/), page _Firmware and backup_.

**0.5.1:** install it with the [old updater](https://tronstoner.github.io/NitroTron3/updater/).

New pedals need the Daisy bootloader once: see [`INSTALL.md`](INSTALL.md), also for installing with `dfu-util`. Binaries, manual, and licenses are attached to every [release](https://github.com/tronstoner/NitroTron3/releases).

## Hardware

- [Daisy Seed 65 MB](https://electro-smith.com/products/daisy-seed) (STM32H750, 480 MHz Cortex-M7, 32-bit float, 48 kHz audio; 64 MB QSPI flash variant)
- [Hothouse DSP Pedal Kit](https://shop.clevelandmusicco.com/products/hothouse-digital-signal-processing-platform-kit) (6 knobs, 3x 3-position toggles, 2 footswitches, LED, true-bypass relay, enclosure)

## Repository

```
NitroTron3/
├── pedals/
│   ├── unified/        # NitroTron3 1.0: all six modules in one firmware
│   ├── nitrotron3m/    # BORDUN and SCHISM as modules
│   ├── chronotron3/    # SPRAWL, MNEMONIC, and VESTIGE
│   ├── nitrolab/       # test bench; ARMITAGE
│   └── nitrotron3/     # firmware 0.5
├── src/core/           # shared DSP blocks, math, control reading
├── app/                # browser editor (TypeScript, Svelte)
├── docs/               # manual, specs, plans, research
├── tools/              # tests on the computer, logging, scripts
├── lib/HothouseExamples/   # submodule with libDaisy and DaisySP
└── .agents/skills/     # recipes for AI agents
```

Start with [`docs/PROJECT.md`](docs/PROJECT.md) for the documentation, and with [`AGENTS.md`](AGENTS.md) for working with AI agents.

## Building

Clone with submodules and build the libraries once:

```sh
git clone --recurse-submodules https://github.com/tronstoner/NitroTron3.git
cd NitroTron3
make -C lib/HothouseExamples/libDaisy
make -C lib/HothouseExamples/DaisySP
```

Build the firmware. To install it, hold both footswitches for 2 seconds first:

```sh
make PEDAL=unified
make PEDAL=unified program-dfu
```

The editor needs [Deno](https://deno.com). With [Task](https://taskfile.dev), `task editor` builds it and shows it at <http://127.0.0.1:8791/>; `task --list` shows all other commands.

## Acknowledgments

- **Steven Schulteis** — the 84 frequency bands of ARMITAGE (`pedals/nitrolab/modules/armitage_bands.h`) are adapted from his excellent [terrarium-poly-octave](https://github.com/schult/terrarium-poly-octave) (MIT), the closest public analysis-based recreation of the EHX POG. Thank you!
- **Étienne Thuillier** — the underlying ERB-PS2 phase-scaling algorithm ([*Real-Time Polyphonic Octave Doubling for the Guitar*](https://core.ac.uk/download/pdf/80719011.pdf)).
- **Émilie Gillet / Mutable Instruments** — the Clouds reverb (`src/core/blocks/clouds/`, MIT) in SPRAWL.
- **Fredrik Lyxzén / [Parasit Studio](https://parasitstudio.com/)** — the PLL in SCHISM and MNEMONIC is inspired by his [Ray Gun Youth](https://parasitstudio.com/pedals/raygunyouth/), the octave-fuzz of firmware 0.5 by his [Eagle Claw](https://parasitstudio.com/pedals/eagleclaw/). Great DIY circuits — go build one.
- **Cleveland Music Co.** (Hothouse) and **Electro-Smith** (Daisy Seed, libDaisy, DaisySP) — the platform this pedal exists on.

## Trademarks

All product names, trademarks, and registered trademarks are property of their respective owners. References are for descriptive and educational purposes only — this project is not affiliated with or endorsed by any mentioned company.

## Updating dependencies

```sh
cd lib/HothouseExamples
git pull
git submodule update --recursive
cd ../..
make -C lib/HothouseExamples/libDaisy clean && make -C lib/HothouseExamples/libDaisy
make -C lib/HothouseExamples/DaisySP clean && make -C lib/HothouseExamples/DaisySP
```
