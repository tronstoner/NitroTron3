# NitroTron3

<p align="center">
  <img src="docs/assets/NitroTron3.jpg" alt="NitroTron3 — illustration of the pedal" width="300">
</p>

A DIY digital effects pedal for bass and guitar built on the [Electro-Smith Daisy Seed](https://electro-smith.com/products/daisy-seed) and [Cleveland Music Co. Hothouse DSP kit](https://shop.clevelandmusicco.com/products/hothouse-digital-signal-processing-platform-kit). Licensed under [GPL v3](LICENSE).

NitroTron3 is a project of [Nitro Mahalia](https://nitromahalia.net) — This pedal packages several of their signature bass-through-synth sounds into a single unit and more: six distinct modules, each doing something not easily found in off-the-shelf pedals. Three of them are loaded at a time, chosen in a browser editor. Voiced for bass, with a guitar setting.

The signal-chain philosophy of this pedal is: **after** whammy and octavers, **before** overdrives and distortion.

**[Editor](https://tronstoner.github.io/NitroTron3/editor/)** · **[Manual (PDF)](docs/manual/USER_MANUAL.pdf)** · **[Installing](INSTALL.md)** · **[Notes for testers](docs/BETA_TESTING.md)** · **[Changelog](CHANGELOG.md)**

The current version is 1.0 beta. The last stable version is [0.5.1](https://github.com/tronstoner/NitroTron3/tree/v0.5.1), with three modes and 24 presets.

## Modules

**BORDUN.** A harmonic companion to the bass, modelled after a specific usage of the Moog MoogerFooger FreqBox (MF-107) — its envelope-gated oscillator mixed in alongside the dry signal, kept clean of sync. An internally generated oscillator, gated and shaped by the bass's own envelope, lays subtle or assertive accompanying harmonics over the input — pure intervals, fifths, octaves, drone-like wash. Placed **before** overdrive in the chain it stacks musically into a saturated sound; on its own it sits as a parallel voice along the played notes. Tracking modes lock the harmony to the played pitch; fixed mode anchors a drone against which the bass moves.

**SPRAWL.** Granular-delay-based texture and soundscape engine. A rolling buffer feeds a grain scheduler whose voices can pitch-shift non-linearly, drift, scatter, and stutter — built to fill the void around the bass, intended for improvisation and experimental performance. Functionally a multi-mode effect on its own: all colouring and texturing stages (decimator/fold, bucket-brigade, worn tape, ringmod, frequency shifter) work on the live input too (K2 at noon). High feedback with the tanh saturator pushes the loop into harmonic cloud blooms; the Bode SSB shifter inside the feedback loop cascades each pass and rapidly grows beyond pitched material.

**SCHISM.** Dynamic bass filter and digital distortion unit, with a fat pitch-tracked synth voice as a third drive option. The filter can self-oscillate in a controlled manner — singing-into-screaming textures that play well into a downstream overdrive or fuzz. Another drive option is a PLL after the Parasit Studio Ray Gun Youth. The phaser is provisional and likely to be replaced with a different effect once a fitting one is found.

**ARMITAGE.** A polyphonic synth voice without pitch tracking. The input is split into 84 frequency bands, and each band drives its own oscillator: FM, wavetables, or the harmonics of the instrument itself. Chords, bends, and noise are followed without note detection. The touch envelope stays with the string over the whole note, so muting it softly is part of the playing.

**MNEMONIC.** A tap-tempo delay in the tradition of the Electro-Harmonix Memory Man and Deluxe Memory Boy. Changing the delay time bends the pitch. Saturation, filtering, and wear sit inside the feedback loop: the longer it rings, the further the sound ages. Two delay lines can interlock into one rhythm; loop, freeze, and spin-up are under the foot.

**VESTIGE.** An automatic looper and freeze. It records each phrase as it is played and keeps what is left of it: one loop, two loops that drift against each other, or a frozen fragment. Rhythms from traditional timelines, slow decay, playback errors, or a shutter take the loops apart again.

All controls are described in the [manual](docs/manual/USER_MANUAL.pdf).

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
