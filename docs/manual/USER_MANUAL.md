---
title: NitroTron3 — User Manual
subtitle: Firmware 1.0 beta
---

<!-- Made by app/manual.ts from manual.md: edit that file, or the texts in app/src/modules. -->

<div class="cover"><img src="assets/pedal-bordun.png" alt="Bordun"/><img src="assets/pedal-sprawl.png" alt="Sprawl"/><img src="assets/pedal-schism.png" alt="Schism"/><img src="assets/pedal-armitage.png" alt="Armitage"/><img src="assets/pedal-mnemonic.png" alt="Mnemonic"/><img src="assets/pedal-vestige.png" alt="Vestige"/></div>

A project of [Nitro Mahalia](https://nitromahalia.net). This pedal
packages several of their signature bass-through-synth sounds into a
single unit and more: six distinct modules, each doing something not
easily found in off-the-shelf pedals. Three of them are loaded at a time,
chosen in a browser editor. Voiced for bass, with a guitar setting. Built on the
Electro-Smith Daisy Seed and Cleveland Music Co. Hothouse DSP kit.

## Modules at a glance

**BORDUN.** A second voice bound to the instrument: sometimes a
shadow, sometimes a fixed point. Inspired by a specific use of the Moog
Moogerfooger FreqBox MF-107, BORDUN places an envelope-gated oscillator beside
the dry signal, without forcing it into conventional synth behaviour. It can
follow the played pitch, lock notes into a chosen octave, or hold a drone while
the instrument moves around it. Use it for clean intervals, fifths and octaves,
detuned bodies, unstable chords, or FM rupture. Before overdrive or fuzz, both
voices fuse into a single larger sound.

**SPRAWL.** A granular delay and texture system for sounds that refuse
to stay where they were played. An 8-second rolling buffer is cut into grains
that can drift, reverse, scatter, repeat, stretch, and lose their original
pitch. The texture stages add crush, fold, bucket-brigade failure, worn tape, or
ring modulation, on the grains or on the live input. Feedback turns
fragments into clouds; frequency shifting inside the loop makes each return
less related to the source until the material spreads beyond recognition.

**SCHISM.** A signal divided, damaged, and rebuilt: drive first, then
filter. Wavefolding, harmonic shaping, a PLL after the Parasit Studio Ray Gun
Youth, and a pitch-tracked synth voice feed a Moog-style ladder, formant filter, or
phaser. The filters range from movement and emphasis to resonance and controlled
self-oscillation. SCHISM is equally suited to precise harmonic construction and
the point where the sound starts to come apart. The phaser is provisional and
may be replaced in a future firmware release.

**ARMITAGE.** A polyphonic synth voice without pitch tracking. The input is split
into 84 frequency bands, and each band drives its own oscillator: FM, wavetables,
or the harmonics of the instrument itself. Chords, bends, and noise are followed
without note detection. The touch envelope stays with the string over the whole
note, so muting it softly is part of the playing.

**MNEMONIC.** A tap-tempo delay in the tradition of the Electro-Harmonix Memory Man
and Deluxe Memory Boy. Changing the delay time bends the pitch. Saturation,
filtering, and wear sit inside the feedback loop: the longer it rings, the further
the sound ages. Two delay lines can interlock into one rhythm; loop, freeze, and
spin-up are under the foot.

**VESTIGE.** An automatic looper and freeze. It records each phrase as it is played
and keeps what is left of it: one loop, two loops that drift against each other, or
a frozen fragment. Rhythms from traditional timelines, slow decay, playback errors,
or a shutter take the loops apart again.

## Hardware overview

- 6 knobs: Knob 1 to Knob 6 (K1 to K6), left to right, top row first
- 3 three-position toggle switches: Switch 1 to Switch 3 (SW1 to SW3)
- 2 footswitches: Footswitch 1, left, and Footswitch 2, right (FS1, FS2)
- 2 LEDs: LED 1, left, and LED 2, right
- USB socket for the editor and for firmware updates

**Switch 3** selects one of the three loaded modules: UP, MIDDLE, or DOWN. Knob 1
to Knob 5, Switch 1, Switch 2, and the footswitches change their function with
the module. **Knob 6** is the mix of dry and effect signal in every module.

A new pedal has Bordun on UP, Sprawl on MIDDLE, and Schism on DOWN, and is set to
bass. To load other modules or to set the pedal to guitar, see _Editor_.

## Stored settings and knob positions

Each module keeps its own sound: all knobs, Switch 1, Switch 2, and the tapped
tempo. After switching on, or after changing the module with Switch 3, the stored
sound plays, not the positions of the knobs.

- A knob takes effect again as soon as it is turned.
- Switch 1 and Switch 2 take effect again as soon as they are moved.
- A module that has never been used starts with the positions of the knobs and
  switches.
- Changes are stored 3 seconds after the last one.

## Reading the symbols

The symbols are the same as in the editor.

| SYMBOL | MEANING |
| :---: | --- |
| ![](assets/knob-two.svg){.icon-legend} | Two directions: different functions left and right of noon, the centre position |
| ![](assets/knob-one.svg){.icon-legend} | One direction: minimum to maximum |
| ![](assets/knob-steps-7.svg){.icon-legend} | Stepped: one mark for each value, up to 15 marks |
| ![](assets/knob-time.svg){.icon-legend} | Two directions with a special function at the end stops (Vestige, Knob 2) |

On the pedal drawings, the word that applies to the present knob position is
printed white on black.

---

# ![BORDUN](assets/band-bordun.png){.band}

BORDUN adds an internally generated oscillator beside the dry instrument. The
input envelope opens and shapes the voice, so it follows the force and timing
of the performance rather than behaving like a continuously running synth.
SW2 determines whether the oscillator holds, locks, or follows pitch; SW1
selects its basic waveform. K4 shapes the spectrum, while K5 moves from added
mass and harmonic structure on the left to input-driven audio-rate FM on the
right.

![Bordun: pedal layout](assets/pedal-bordun.png){.pedal-layout}

## Controls

| CONTROL | FUNCTION |
|---|---|
| ![](assets/knob-two-25.svg){.ctl-icon} **Note / interval**<br/><span class="ctl-id">Knob 1</span> | <span class="block"><span class="pos">SW2 UP Fixed</span> **Note**</span><span class="line"><span class="side">Left</span>Lower notes, down to −12 semitones, stepped.</span><span class="line"><span class="side">Noon</span>A.</span><span class="line"><span class="side">Right</span>Higher notes, up to +12 semitones, stepped.</span><span class="block"><span class="pos">SW2 MIDDLE / DOWN</span> **Interval**</span><span class="line"><span class="side">Left</span>Down to −12 semitones, stepped.</span><span class="line"><span class="side">Noon</span>Unison.</span><span class="line"><span class="side">Right</span>Up to +12 semitones, stepped.</span> |
| ![](assets/knob-steps-7.svg){.ctl-icon} **Octave**<br/><span class="ctl-id">Knob 2</span> | <span class="block"><span class="pos">SW2 UP Fixed</span></span><span class="block">Octave of the drone note.</span><span class="block"><span class="pos">SW2 MIDDLE Octave-lock</span></span><span class="block">Octave into which the played note is placed.</span><span class="block"><span class="pos">SW2 DOWN Direct</span></span><span class="block">Octaves added to the played note.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Fine tune**<br/><span class="ctl-id">Knob 3</span> | <span class="line"><span class="side">Left</span>Down to −50 cents.</span><span class="line"><span class="side">Noon</span>No detuning.</span><span class="line"><span class="side">Right</span>Up to +50 cents.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Filter / fold**<br/><span class="ctl-id">Knob 4</span> | <span class="block"><span class="pos">SW1 UP / DOWN</span> **Filter**</span><span class="line"><span class="side">Left</span>Low-pass filter closes from 8 kHz to 250 Hz, with more saturation.</span><span class="line"><span class="side">Noon</span>Open.</span><span class="line"><span class="side">Right</span>High-pass filter rises from 20 Hz to 2 kHz.</span><span class="block"><span class="pos">SW1 MIDDLE Triangle</span> **Filter / fold**</span><span class="line"><span class="side">Left</span>Low-pass filter closes.</span><span class="line"><span class="side">Noon</span>Open.</span><span class="line"><span class="side">Right</span>Wavefolding increases.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Voice**<br/><span class="ctl-id">Knob 5</span> | <span class="block"><span class="pos">SW1 UP Saw</span></span><span class="line"><span class="side">Left</span>Detuned unison, up to 7 voices.</span><span class="line"><span class="side">Noon</span>One oscillator.</span><span class="line"><span class="side">Right</span>Through-zero FM from the instrument. Depth follows knob and input level.</span><span class="block"><span class="pos">SW1 MIDDLE Triangle</span></span><span class="line"><span class="side">Left</span>Just-intonation chord, voices enter one by one.</span><span class="line"><span class="side">Noon</span>One oscillator.</span><span class="line"><span class="side">Right</span>Through-zero FM from the instrument. Depth follows knob and input level.</span><span class="block"><span class="pos">SW1 DOWN Square</span></span><span class="line"><span class="side">Left</span>Pulse-width modulation, first deeper, then faster.</span><span class="line"><span class="side">Noon</span>One oscillator.</span><span class="line"><span class="side">Right</span>Through-zero FM from the instrument. Depth follows knob and input level.</span> |
| ![](assets/knob-one.svg){.ctl-icon} **Mix**<br/><span class="ctl-id">Knob 6</span> | <span class="block">Dry instrument to effect only, equal-power crossfade.</span> |
| **Waveform**<br/><span class="ctl-id">Switch 1</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Saw</span> </span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Triangle</span> </span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Square</span> </span> |
| **Pitch mode**<br/><span class="ctl-id">Switch 2</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Fixed</span> Knob 1 selects the note, Knob 2 the octave.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Octave-lock</span> The played note, placed in the octave selected by Knob 2.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Direct</span> The oscillator follows the played pitch, including bends.</span> |

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1** | No function. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | Off. |
| **LED 2** | On: effect on. Off: bypass. |

---

# ![SPRAWL](assets/band-sprawl.png){.band}

SPRAWL continuously records into an 8-second buffer and releases the material
through eight granular voices. Away from noon, K2 opens the buffer in either
forward or reverse; at noon, the grains stay on the live input without delay. SW1 selects the type of damage or transformation.
SW2 determines whether the grains keep an interval, scatter across harmonics,
or pass through a frequency shifter. K5 places reverb to the left of noon and
feedback to the right: one widens the space, the other lets the space begin to
consume the source.

![Sprawl: pedal layout](assets/pedal-sprawl.png){.pedal-layout}

## Controls

| CONTROL | FUNCTION |
|---|---|
| **Interval / shift**<br/><span class="ctl-id">Knob 1</span> | <span class="block"><span class="pos">SW2 UP Interval</span> ![](assets/knob-two-25.svg){.ctl-icon} **Interval**</span><span class="line"><span class="side">Left</span>Down to −12 semitones, stepped.</span><span class="line"><span class="side">Noon</span>Unison.</span><span class="line"><span class="side">Right</span>Up to +12 semitones, stepped.</span><span class="block"><span class="pos">SW2 MIDDLE Cloud</span> ![](assets/knob-two.svg){.ctl-icon} **Interval**</span><span class="line"><span class="side">Left</span>Down to one octave below.</span><span class="line"><span class="side">Noon</span>Around unison.</span><span class="line"><span class="side">Right</span>Up to three octaves above.</span><span class="block"><span class="pos">SW2 DOWN Shift</span> ![](assets/knob-two.svg){.ctl-icon} **Shift**</span><span class="line"><span class="side">Left</span>Shifts down, up to about 1 kHz.</span><span class="line"><span class="side">Noon</span>No shift.</span><span class="line"><span class="side">Right</span>Shifts up, up to about 1 kHz.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Buffer**<br/><span class="ctl-id">Knob 2</span> | <span class="line"><span class="side">Left</span>Reverse playback. Longer echo towards the left, up to 1 s. Tap tempo reaches 7 s.</span><span class="line"><span class="side">Noon</span>Live, no delay.</span><span class="line"><span class="side">Right</span>Forward playback. Longer echo towards the right, up to 1 s. Tap tempo reaches 7 s.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Character**<br/><span class="ctl-id">Knob 3</span> | <span class="line"><span class="side">Left</span>More diffusion, the grains smear into each other.</span><span class="line"><span class="side">Noon</span>Even stream of grains.</span><span class="line"><span class="side">Right</span>Varying grain lengths, scatter, random reverse, bursts on the attack.</span> |
| **Texture / colour**<br/><span class="ctl-id">Knob 4</span> | <span class="block"><span class="pos">SW1 UP Crush/Fold</span> ![](assets/knob-two.svg){.ctl-icon} **Texture**</span><span class="line"><span class="side">Left</span>Sample-rate reduction.</span><span class="line"><span class="side">Noon</span>Clean.</span><span class="line"><span class="side">Right</span>Wavefolding.</span><span class="block"><span class="pos">SW1 MIDDLE BBD/Tape</span> ![](assets/knob-two.svg){.ctl-icon} **Colour**</span><span class="line"><span class="side">Left</span>Bucket-brigade delay sound: reduced sample rate, crushing, unstable clock.</span><span class="line"><span class="side">Noon</span>Clean.</span><span class="line"><span class="side">Right</span>Tape sound: saturation, wow and flutter, treble loss.</span><span class="block"><span class="pos">SW1 DOWN Ring mod</span> ![](assets/knob-one.svg){.ctl-icon} **Texture**</span><span class="block">Lower third: tremolo, 1 to 15 Hz. Above: pitch-tracked ring modulation.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Reverb / feedback**<br/><span class="ctl-id">Knob 5</span> | <span class="line"><span class="side">Left</span>More reverb.</span><span class="line"><span class="side">Noon</span>Both off.</span><span class="line"><span class="side">Right</span>More feedback into the buffer, up to sustained drones.</span> |
| ![](assets/knob-one.svg){.ctl-icon} **Mix**<br/><span class="ctl-id">Knob 6</span> | <span class="block">Dry instrument to effect only, equal-power crossfade.</span> |
| **Texture type**<br/><span class="ctl-id">Switch 1</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Crush/Fold</span> Decimator left, wavefolder right on Knob 4.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE BBD/Tape</span> Bucket-brigade left, tape right on Knob 4.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Ring mod</span> Tremolo and ring modulation on Knob 4.</span> |
| **Harmony type**<br/><span class="ctl-id">Switch 2</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Interval</span> All grains play at one fixed interval.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Cloud</span> Grains spread over neighbouring harmonic intervals.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Shift</span> Frequency shifter inside the feedback loop. Grains stay at unison.</span> |

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1** | **Tap twice or more:** Sets the echo time, 0.1 to 7 s. Turning Knob 2 cancels the tapped time. With Knob 2 at noon there is no echo, and the tapped time has no effect.<br/>**Hold, 0.5 s:** Freezes the buffer. Nothing new is recorded, the grains keep playing what is in it. Hold again to release it. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 2** | **Tap:** Bypass. Echoes and feedback fade out on their own.<br/>**Hold, 0.5 s:** Clears everything: bypass on, buffer empty, freeze off. |
| **LED 1** | Flashes in the echo time. Buffer frozen: on, with short gaps in the echo time. |
| **LED 2** | On: effect on. Off: bypass. |

---

# ![SCHISM](assets/band-schism.png){.band}

SCHISM is a two-stage chain: source/drive into filter. SW1 selects what enters
the filter: wavefolding and harmonic shaping, a PLL, or a pitch-tracked synth
oscillator. SW2 selects the filter:
Moog-style ladder, Grendel-style formant, or six-stage phaser. K1-K3 control the
selected filter; K4 controls the selected source; K5 sets how hard the filter is
hit. The range extends from controlled reinforcement to self-oscillation,
clipping, sputter, and broken digital edges, with no attempt to hide the
transitions between them.

![Schism: pedal layout](assets/pedal-schism.png){.pedal-layout}

## Controls

| CONTROL | FUNCTION |
|---|---|
| ![](assets/knob-one.svg){.ctl-icon} **Cutoff / vowel / centre**<br/><span class="ctl-id">Knob 1</span> | <span class="block"><span class="pos">SW2 UP Moog</span> **Cutoff**</span><span class="block">Filter cutoff, 20 Hz to 8 kHz.</span><span class="block"><span class="pos">SW2 MIDDLE Grendel</span> **Vowel**</span><span class="block">Vowel position, from closed “oo” to open “ee”.</span><span class="block"><span class="pos">SW2 DOWN Phaser</span> **Centre**</span><span class="block">Centre frequency of the phaser.</span> |
| **Resonance / size / response**<br/><span class="ctl-id">Knob 2</span> | <span class="block"><span class="pos">SW2 UP Moog</span> ![](assets/knob-one.svg){.ctl-icon} **Resonance**</span><span class="block">Resonance up to self-oscillation.</span><span class="block"><span class="pos">SW2 MIDDLE Grendel</span> ![](assets/knob-one.svg){.ctl-icon} **Size**</span><span class="block">Mouth size: large and low to small and high.</span><span class="block"><span class="pos">SW2 DOWN Phaser</span> ![](assets/knob-two.svg){.ctl-icon} **Response**</span><span class="line"><span class="side">Left</span>Notches, the classic phaser. Second half of the travel: wider sweep.</span><span class="line"><span class="side">Noon</span>No filtering.</span><span class="line"><span class="side">Right</span>Resonant peaks. Second half of the travel: wider sweep.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Envelope / LFO**<br/><span class="ctl-id">Knob 3</span> | <span class="block"><span class="pos">SW2 UP Moog</span> **Envelope**</span><span class="line"><span class="side">Left</span>Playing opens the filter slowly.</span><span class="line"><span class="side">Noon</span>No movement.</span><span class="line"><span class="side">Right</span>Playing opens the filter at once; further right it closes faster.</span><span class="block"><span class="pos">SW2 MIDDLE Grendel</span> **Envelope**</span><span class="line"><span class="side">Left</span>Playing moves the vowel towards “ee”.</span><span class="line"><span class="side">Noon</span>No movement.</span><span class="line"><span class="side">Right</span>Playing moves the vowel towards “oo”.</span><span class="block"><span class="pos">SW2 DOWN Phaser</span> **LFO**</span><span class="line"><span class="side">Left</span>Triangle LFO, faster towards the left.</span><span class="line"><span class="side">Noon</span>No movement.</span><span class="line"><span class="side">Right</span>Random steps, faster towards the right. Each note starts a new step.</span> |
| **Drive / PLL type / synth**<br/><span class="ctl-id">Knob 4</span> | <span class="block"><span class="pos">SW1 UP Cheby/Fold</span> ![](assets/knob-two.svg){.ctl-icon} **Drive**</span><span class="line"><span class="side">Left</span>Chebyshev waveshaper: octave up, metallic harmonics.</span><span class="line"><span class="side">Noon</span>Clean.</span><span class="line"><span class="side">Right</span>Sine wavefolder.</span><span class="block"><span class="pos">SW1 MIDDLE PLL</span> ![](assets/knob-steps-13.svg){.ctl-icon} **PLL type**</span><span class="block">Preselected PLL settings inspired by the Ray Gun Youth: unstable tracking, octaves, fifths, higher multiples.</span><span class="block"><span class="pos">SW1 DOWN Synth</span> ![](assets/knob-two.svg){.ctl-icon} **Synth**</span><span class="line"><span class="side">Left</span>Up to 7 detuned saws.</span><span class="line"><span class="side">Noon</span>Single saw.</span><span class="line"><span class="side">Right</span>Pulse-width modulation, first deeper, then faster.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Filter drive**<br/><span class="ctl-id">Knob 5</span> | <span class="line"><span class="side">Left</span>Less level into the filter, down to −12 dB.</span><span class="line"><span class="side">Noon</span>Unity.</span><span class="line"><span class="side">Right</span>More level into the filter, up to × 8.</span> |
| ![](assets/knob-one.svg){.ctl-icon} **Mix**<br/><span class="ctl-id">Knob 6</span> | <span class="block">Dry instrument to effect only, equal-power crossfade.</span> |
| **Drive type**<br/><span class="ctl-id">Switch 1</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Cheby/Fold</span> Chebyshev waveshaper left, wavefolder right on Knob 4.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE PLL</span> PLL square wave, 13 types on Knob 4.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Synth</span> Pitch-tracked oscillator, waveform on Knob 4.</span> |
| **Filter type**<br/><span class="ctl-id">Switch 2</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Moog</span> Moog-style ladder low-pass filter.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Grendel</span> Grendel-style formant filter.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Phaser</span> Six-stage phaser.</span> |

## PLL

The PLL is inspired by the [Ray Gun Youth](https://parasitstudio.com/pedals/raygunyouth/)
by Parasit Studio: an oscillator chases the input and never quite settles. Knob 4
steps through 13 preselected settings, from unstable tracking to octaves, fifths, and
higher multiples. This is work in progress; the selection may change.

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1** | No function. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | Off. |
| **LED 2** | On: effect on. Off: bypass. |

---

# ![ARMITAGE](assets/band-armitage.png){.band}

ARMITAGE splits the input into 84 frequency bands. Each band controls the level
and the pitch of its own oscillator, so chords, bends, and noises are followed
without a pitch tracker. Switch 1 selects the voice: FM, wavetable, or a voice
that shifts the harmonics, the frequency, or the pitch. Switch 2 sets the octave.
Knob 4 and Knob 5 move the sound with each note and with an LFO.

![Armitage: pedal layout](assets/pedal-armitage.png){.pedal-layout}

## Controls

| CONTROL | FUNCTION |
|---|---|
| **FM ratio / wavetable / model**<br/><span class="ctl-id">Knob 1</span> | <span class="block"><span class="pos">SW1 UP FM</span> ![](assets/knob-steps-11.svg){.ctl-icon} **FM ratio**</span><span class="block">0.5, 1, 1.41, 1.5, 1.73, 2, 2.5, 2.73, 3, 3.5, 4.</span><span class="block"><span class="pos">SW1 MIDDLE Wavetable</span> ![](assets/knob-steps-11.svg){.ctl-icon} **Wavetable**</span><span class="block">Saw, Pulse, PWM, Sync, Vocal, Wood, Brass, Organ, PPG, Metal, Lo-fi.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift</span> ![](assets/knob-steps-3.svg){.ctl-icon} **Model**</span><span class="block">Harmonics, frequency shift, interval.</span> |
| **Feedback / resonance / timbre / harmonic / shift / interval**<br/><span class="ctl-id">Knob 2</span> | <span class="block"><span class="pos">SW1 UP FM</span> ![](assets/knob-one.svg){.ctl-icon} **Feedback**</span><span class="block">Feedback of the FM modulator.</span><span class="block"><span class="pos">SW1 MIDDLE Wavetable, Saw and Pulse</span> ![](assets/knob-one.svg){.ctl-icon} **Resonance**</span><span class="block">Resonance of the filter. Saw and Pulse have a single wave.</span><span class="block"><span class="pos">SW1 MIDDLE Wavetable, other wavetables</span> ![](assets/knob-one.svg){.ctl-icon} **Timbre**</span><span class="block">Position in the wavetable, continuous.</span><span class="block"><span class="pos">SW1 MIDDLE Wavetable, Lo-fi</span> ![](assets/knob-one.svg){.ctl-icon} **Timbre**</span><span class="block">Position in the wavetable, 16 steps.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift, Harmonics</span> ![](assets/knob-one.svg){.ctl-icon} **Harmonic**</span><span class="block">Harmonic number, 1 to 6, crossfaded.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift, Frequency shift</span> ![](assets/knob-two.svg){.ctl-icon} **Shift**</span><span class="line"><span class="side">Left</span>Shifts down, up to 800 Hz.</span><span class="line"><span class="side">Noon</span>No shift.</span><span class="line"><span class="side">Right</span>Shifts up, up to 800 Hz.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift, Interval</span> ![](assets/knob-two-25.svg){.ctl-icon} **Interval**</span><span class="line"><span class="side">Left</span>Down to −12 semitones, stepped.</span><span class="line"><span class="side">Noon</span>Unison.</span><span class="line"><span class="side">Right</span>Up to +12 semitones, stepped.</span> |
| **FM amount / filter / fundamental / tracking / detune**<br/><span class="ctl-id">Knob 3</span> | <span class="block"><span class="pos">SW1 UP FM</span> ![](assets/knob-one.svg){.ctl-icon} **FM amount**</span><span class="block">FM depth, limited per band so that it does not alias.</span><span class="block"><span class="pos">SW1 MIDDLE Wavetable</span> ![](assets/knob-one.svg){.ctl-icon} **Filter**</span><span class="block">Low-pass filter, 250 Hz to 16 kHz.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift, Harmonics</span> ![](assets/knob-one.svg){.ctl-icon} **Fundamental**</span><span class="block">Crossfade from the harmonic to the fundamental.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift, Frequency shift</span> ![](assets/knob-one.svg){.ctl-icon} **Tracking**</span><span class="block">Same shift for every band, to a shift proportional to its frequency.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift, Interval</span> ![](assets/knob-two.svg){.ctl-icon} **Detune**</span><span class="line"><span class="side">Left</span>Down to −50 cents.</span><span class="line"><span class="side">Noon</span>No detuning.</span><span class="line"><span class="side">Right</span>Up to +50 cents.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Touch**<br/><span class="ctl-id">Knob 4</span> | <span class="block"><span class="pos">SW1 UP FM</span></span><span class="line"><span class="side">Left</span>Each note opens the FM amount and closes again, 0.3 s at the left end.</span><span class="line"><span class="side">Noon</span>Slowest decay, 14 s.</span><span class="line"><span class="side">Right</span>Each note opens the FM amount slowly, up to 8 s at the right end.</span><span class="block"><span class="pos">SW1 MIDDLE Wavetable</span></span><span class="line"><span class="side">Left</span>Each note opens the filter, with most wavetables also the timbre, and closes again, 0.3 s at the left end.</span><span class="line"><span class="side">Noon</span>Slowest decay, 14 s.</span><span class="line"><span class="side">Right</span>Each note opens the filter, with most wavetables also the timbre, slowly, up to 8 s at the right end.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift</span></span><span class="block">No function in this position.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **LFO**<br/><span class="ctl-id">Knob 5</span> | <span class="block"><span class="pos">SW1 UP FM</span></span><span class="line"><span class="side">Left</span>Triangle LFO on feedback and FM amount, faster towards the left.</span><span class="line"><span class="side">Noon</span>Off.</span><span class="line"><span class="side">Right</span>Three-step LFO on feedback and FM amount, faster towards the right.</span><span class="block"><span class="pos">SW1 MIDDLE Wavetable</span></span><span class="line"><span class="side">Left</span>Triangle LFO, faster towards the left. Targets depend on the wavetable.</span><span class="line"><span class="side">Noon</span>Off.</span><span class="line"><span class="side">Right</span>Three-step LFO, faster towards the right. Targets depend on the wavetable.</span><span class="block"><span class="pos">SW1 DOWN Harm./Shift</span></span><span class="block">No function in this position.</span> |
| ![](assets/knob-one.svg){.ctl-icon} **Mix**<br/><span class="ctl-id">Knob 6</span> | <span class="block">Dry instrument to effect only, equal-power crossfade.</span> |
| **Voice**<br/><span class="ctl-id">Switch 1</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP FM</span> FM voice.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Wavetable</span> Wavetable voice with filter.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Harm./Shift</span> Harmonics, frequency shift or interval, selected with Knob 1.</span> |
| **Octave**<br/><span class="ctl-id">Switch 2</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP +1 octave</span> One octave above the played note.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE As played</span> At the played pitch.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN −1 octave</span> One octave below the played note.</span> |

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1** | No function. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | Off. |
| **LED 2** | On: effect on. Off: bypass. |

---

# ![MNEMONIC](assets/band-mnemonic.png){.band}

MNEMONIC is a delay with a tapped tempo. Knob 2 sets the delay time as a fraction
or a multiple of the tapped beat. When the delay time changes, the pitch of the
repeats bends, as on a tape machine. Tone and colour are inside the feedback loop,
so each repeat is darker, thinner, or more worn than the one before. Switch 2 adds
a second delay line or a PLL square wave. Switch 1 selects what holding Footswitch
1 does.

![Mnemonic: pedal layout](assets/pedal-mnemonic.png){.pedal-layout}

## Controls

| CONTROL | FUNCTION |
|---|---|
| ![](assets/knob-two.svg){.ctl-icon} **Tone**<br/><span class="ctl-id">Knob 1</span> | <span class="line"><span class="side">Left</span>Low-pass: repeats get darker.</span><span class="line"><span class="side">Noon</span>Full range.</span><span class="line"><span class="side">Right</span>High-pass: repeats get thinner.</span> |
| ![](assets/knob-two-11.svg){.ctl-icon} **Division**<br/><span class="ctl-id">Knob 2</span> | <span class="line"><span class="side">Left</span>Shorter than the tapped beat: 3/4, 2/3, 1/2, 1/3, 1/4.</span><span class="line"><span class="side">Noon</span>1/1, the tapped beat.</span><span class="line"><span class="side">Right</span>Longer than the tapped beat: 4/3, 3/2, 2/1, 3/1, 4/1.</span> |
| **Modulation / shift / PLL type**<br/><span class="ctl-id">Knob 3</span> | <span class="block"><span class="pos">SW2 UP Delay</span> ![](assets/knob-two.svg){.ctl-icon} **Modulation**</span><span class="line"><span class="side">Left</span>Phaser before dry and delay signal, faster towards the left.</span><span class="line"><span class="side">Noon</span>Off.</span><span class="line"><span class="side">Right</span>Flanger before dry and delay signal, faster towards the right.</span><span class="block"><span class="pos">SW2 MIDDLE Two delays</span> ![](assets/knob-two-27.svg){.ctl-icon} **Shift**</span><span class="line"><span class="side">Left</span>Shifts the second line down, 13 semitone steps, E2 to E3.</span><span class="line"><span class="side">Noon</span>No shift.</span><span class="line"><span class="side">Right</span>Shifts the second line up, 13 semitone steps, E3 to E4.</span><span class="block"><span class="pos">SW2 DOWN PLL</span> ![](assets/knob-steps-15.svg){.ctl-icon} **PLL type**</span><span class="block">Preselected PLL settings inspired by the Ray Gun Youth: unstable tracking, octaves, fifths, higher multiples.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Colour**<br/><span class="ctl-id">Knob 4</span> | <span class="line"><span class="side">Left</span>Bucket-brigade delay sound: reduced sample rate, crushing, unstable clock.</span><span class="line"><span class="side">Noon</span>Clean.</span><span class="line"><span class="side">Right</span>Tape sound: saturation, wow and flutter, treble loss.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Reverb / feedback**<br/><span class="ctl-id">Knob 5</span> | <span class="line"><span class="side">Left</span>More reverb, with decaying repeats.</span><span class="line"><span class="side">Noon</span>Single repeat.</span><span class="line"><span class="side">Right</span>More feedback, up to self-oscillation.</span> |
| ![](assets/knob-one.svg){.ctl-icon} **Mix**<br/><span class="ctl-id">Knob 6</span> | <span class="block">Dry instrument to effect only, equal-power crossfade.</span> |
| **FS1 hold**<br/><span class="ctl-id">Switch 1</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Spin up</span> While FS1 is held, delay time falls and feedback rises. Release to return.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Loop</span> Hold FS1 to record up to 16 s, release to play the loop into the delay.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Freeze</span> Hold FS1, release to sustain the last 0.4 s. FS2 hold clears it.</span> |
| **Mode**<br/><span class="ctl-id">Switch 2</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Delay</span> One delay line.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Two delays</span> Second, narrow-band delay line with its own rhythm.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN PLL</span> The input is converted to a PLL square wave before the delay.</span> |

## Two delays

With Switch 2 on MIDDLE, a second, quieter delay line with the sound of a telephone
plays its own rhythm. It depends on the division selected with Knob 2:

<table class="divisions">
<tr><th>Knob 2</th><td>1/4</td><td>1/3</td><td>1/2</td><td>2/3</td><td>3/4</td><td>1/1</td><td>4/3</td><td>3/2</td><td>2/1</td><td>3/1</td><td>4/1</td></tr>
<tr><th>Second line</th><td>1/2</td><td>1/2</td><td>3/4</td><td>1/1</td><td>1/2</td><td>3/4</td><td>1/1</td><td>1/1</td><td>3/4</td><td>1/1</td><td>3/2</td></tr>
</table>

## PLL

The PLL is inspired by the [Ray Gun Youth](https://parasitstudio.com/pedals/raygunyouth/)
by Parasit Studio: an oscillator chases the input and never quite settles. Knob 3
steps through 15 preselected settings, from unstable tracking to octaves, fifths, and
higher multiples. This is work in progress; the selection may change.

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1** | **Tap twice or more:** Sets the beat, up to 2 s. The pedal uses the last four intervals.<br/><span class="pos">SW1 UP Spin up</span> **Hold:** Delay time falls and feedback rises while the switch is held. Release to return.<br/><span class="pos">SW1 MIDDLE Loop</span> **Hold:** Records while the switch is held, up to 16 s. Release to play the loop into the delay. Hold again to record a new one.<br/><span class="pos">SW1 DOWN Freeze</span> **Hold:** Release to sustain the last 0.4 s. Hold again to freeze another sound. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 2** | **Tap:** Bypass. Repeats fade out on their own.<br/>**Hold, 0.5 s:** Clears everything: bypass on, repeats, loop, and freeze removed. |
| **LED 1** | Flashes in the delay time. |
| **LED 2** | On: effect on. Off: bypass. Recording a loop: on. Loop playing: fast blinking, in bypass slow and dim. |

---

# ![VESTIGE](assets/band-vestige.png){.band}

VESTIGE records without a footswitch. Recording starts when a note is played and
ends when the sound falls silent or the time set with Knob 2 is reached. The phrase
then repeats. Switch 1 selects one loop, two loops, or freeze. Knob 3 changes the
loops with rhythms, errors, or a shutter, depending on Switch 2.

![Vestige: pedal layout](assets/pedal-vestige.png){.pedal-layout}

## Controls

| CONTROL | FUNCTION |
|---|---|
| ![](assets/knob-two.svg){.ctl-icon} **Speed**<br/><span class="ctl-id">Knob 1</span> | <span class="line"><span class="side">Left</span>Crossfades to half speed.</span><span class="line"><span class="side">Noon</span>Normal speed.</span><span class="line"><span class="side">Right</span>Crossfades to double speed.</span> |
| ![](assets/knob-time.svg){.ctl-icon} **Time**<br/><span class="ctl-id">Knob 2</span> | <span class="block"><span class="pos">SW1 UP / MIDDLE</span></span><span class="line"><span class="side">Left</span>Reverse playback.</span><span class="line"><span class="side">Noon</span>5 ms, the shortest time.</span><span class="line"><span class="side">Right</span>Forward playback.</span><span class="block">See _Time_.</span><span class="block"><span class="pos">SW1 DOWN Freeze</span></span><span class="block">The knob sets the time base for Knob 3. Left and right are the same.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Rhythm / errors / shutter**<br/><span class="ctl-id">Knob 3</span> | <span class="block"><span class="pos">SW2 UP Rhythm</span> **Rhythm**</span><span class="line"><span class="side">Left</span>Patterns from traditional timelines, denser towards the left.</span><span class="line"><span class="side">Noon</span>Off.</span><span class="line"><span class="side">Right</span>Euclidean patterns in odd cycles, denser towards the right.</span><span class="block"><span class="pos">SW2 MIDDLE Random</span> **Errors**</span><span class="line"><span class="side">Left</span>The loop wears out with each pass.</span><span class="line"><span class="side">Noon</span>Off.</span><span class="line"><span class="side">Right</span>Timing, level and playback errors, more towards the right.</span><span class="block"><span class="pos">SW2 DOWN Shutter</span> **Shutter**</span><span class="line"><span class="side">Left</span>Even pulses, 0.5 to 24 per Time period.</span><span class="line"><span class="side">Noon</span>Open.</span><span class="line"><span class="side">Right</span>11 Euclidean patterns.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Colour**<br/><span class="ctl-id">Knob 4</span> | <span class="line"><span class="side">Left</span>Bucket-brigade delay sound: reduced sample rate, crushing, unstable clock.</span><span class="line"><span class="side">Noon</span>Clean.</span><span class="line"><span class="side">Right</span>Tape sound: saturation, wow and flutter, treble loss.</span> |
| ![](assets/knob-two.svg){.ctl-icon} **Repeats / fade / sustain**<br/><span class="ctl-id">Knob 5</span> | <span class="block"><span class="pos">SW1 UP One loop</span> **Repeats / fade**</span><span class="line"><span class="side">Left</span>Number of repeats, 8 down to 1.</span><span class="line"><span class="side">Noon</span>Endless.</span><span class="line"><span class="side">Right</span>Fade in and out, up to 6 s.</span><span class="block"><span class="pos">SW1 MIDDLE Two loops</span> **Repeats / fade**</span><span class="line"><span class="side">Left</span>Number of repeats, 16 down to 2.</span><span class="line"><span class="side">Noon</span>Endless.</span><span class="line"><span class="side">Right</span>Fade in and out, up to 6 s.</span><span class="block"><span class="pos">SW1 DOWN Freeze</span> **Sustain / fade**</span><span class="line"><span class="side">Left</span>Sustain time, 12 s down to 1 s.</span><span class="line"><span class="side">Noon</span>Endless.</span><span class="line"><span class="side">Right</span>Fade in and out, up to 6 s.</span> |
| ![](assets/knob-one.svg){.ctl-icon} **Mix**<br/><span class="ctl-id">Knob 6</span> | <span class="block">Dry instrument to effect only, equal-power crossfade.</span> |
| **Loops**<br/><span class="ctl-id">Switch 1</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP One loop</span> A new phrase replaces it.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Two loops</span> Two loops at a time.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Freeze</span> Sustains a 0.4 s fragment.</span> |
| **Knob 3 mode**<br/><span class="ctl-id">Switch 2</span> | <span class="block">![](assets/switch-up.svg){.ctl-icon} <span class="pos">UP Rhythm</span> Repeated and silent steps in fixed patterns.</span><span class="block">![](assets/switch-middle.svg){.ctl-icon} <span class="pos">MIDDLE Random</span> Wear and playback errors.</span><span class="block">![](assets/switch-down.svg){.ctl-icon} <span class="pos">DOWN Shutter</span> Opens and closes the loops in time.</span> |

## Time

Knob 2 has its own scale. In this example, a phrase of 1.2 s was played and the knob
is set to 280 ms, so the loop is 280 ms long.

![Scale of the Time knob](assets/time.png){.time}

**Between the end stops:** the knob sets a time from 5 ms to 8 s. Each phrase is fitted to that time or to 3/4, 2/3, 1/2, 1/3, 1/4, 1/6 or 1/8 of it, whichever is closest. Playing loops follow the knob, their pitch stays.

**At either end stop:** free. The loop is exactly as long as the phrase, up to 8 s, and its length becomes the new time. Loops already playing keep their length. LED 1 is inverted.

## Shutter

With Switch 2 on DOWN, Knob 3 opens and closes the loops in time. Left of noon, it
selects the number of pulses in the time set with Knob 2. Right of noon, it selects
a pattern.

| KNOB 3 | VALUES FROM NOON TO THE END STOP |
|---|---|
| **Left:** pulses | 0.5, 1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 16, 24 |
| **Right:** patterns | 3 hits in 8, 2 hits in 5, 5 hits in 12, 4 hits in 9, 5 hits in 9, 7 hits in 12, 3 hits in 5, 5 hits in 8, 11 hits in 15, 7 hits in 9, 13 hits in 15 |

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1** | **Tap three times or more:** Sets the time. Two intervals in a row must be about equal. Turning Knob 2 cancels the tapped time. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 2** | **Tap:** On / off. Off fades the loops out with the time set with Knob 5 and then deletes them.<br/>**Hold, 0.7 s:** Keeps the loops. Nothing new is recorded, and the loops stay when the effect is switched off. Hold again to end it.<br/>Selecting VESTIGE with Switch 3 while the pedal is off also deletes loops that are not kept. |
| **LED 1** | Flashes in time. Knob 2 at an end stop: on, with short gaps in time. |
| **LED 2** | On: effect on. Off: effect off. Recording: flickers. Loops kept: blinks, slower when the effect is off. |

If Vestige records too easily or not at all, set the input sensitivity in the editor.

---

# Presets

Every module has its current sound and two presets. The current sound is stored
automatically, presets are saved by hand. A preset contains all knobs, Switch 1, Switch
2, and the tapped tempo. Recorded loops, frozen sounds, and bypass are not stored.

The pedal always starts with the current sound, switched on. On / off applies to the
whole pedal: it stays the same when Switch 3 selects another module.

## Preset mode

Press both footswitches together and release them. Both LEDs flash alternately:
preset mode is open. It stays open until one of these is done:

| CONTROL | FUNCTION |
|---|---|
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1 or 2, tap** | Loads preset 1 or 2. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1 or 2, hold** | Saves the sound to preset 1 or 2 after 1.5 s. The LED on that side starts to blink when it is saved. |
| ![](assets/footswitch.svg){.ctl-icon} **Footswitch 1 + 2** | Returns to the current sound. |

An empty preset cannot be loaded; preset mode stays open.

| LEDS | MEANING |
|---|---|
| **Both flash alternately** | Preset mode is open. |
| **One on, 1 s** | Preset 1, left, or preset 2, right, is loaded. |
| **One blinks, 2 s** | Saved to preset 1, left, or preset 2, right. |
| **Both on, 1 s** | Current sound. |

## Changing a preset

Changes to a loaded preset are temporary. They stay when another module is
selected with Switch 3. They are lost when another sound is loaded or the pedal is
switched off, unless they are saved.

To return to the saved version, load the preset again.

---

# Editor

The editor runs in the browser. It shows the pedal with the functions of all
controls, and it needs no installation.

**<https://tronstoner.github.io/NitroTron3/editor/>**

Click _Manual_ there to open this manual.

![The editor](assets/editor.png){.screen}

Connecting requires Chrome, Edge, or Opera on a computer. In other browsers, the
editor shows the modules, but it cannot connect.

## Connecting

1. Connect the pedal to the computer with a USB data cable and switch it on.
2. Click _Connect_ and select the pedal in the list of the browser.

The browser remembers the pedal. From then on, the editor connects when the page
is opened or the pedal is plugged in.

## Sounds

A knob turned in the editor changes the sound at once, and a knob turned on the
pedal moves in the editor. Click a control to read what it does. To change a
switch, click it once to select it, then click the position. On a phone, each tap on a
switch moves it to the next position.

Below the pedal:

- **Play:** _No preset_ plays the current sound. _Preset 1_ and _Preset 2_ load a preset.
  _changed_ means: the preset was changed and not saved.
- **Save as:** stores what is playing as preset 1 or 2.
- **Examples:** three sounds per module. An example overwrites nothing until it is saved.
- **Undo** (also Ctrl+Z, on a Mac Cmd+Z): takes back one step made in the editor, which is a
  turn of a knob, a switch, a loaded sound, an overwritten preset, or a chosen module.

## Choosing modules

1. Click the module at the position to change, then _Change_.
2. Choose one of the six modules.
3. Click _Restart pedal_. The pedal plays the old modules until then.

_Undo changes_ returns to the modules and the instrument on the pedal. Changes are also
dropped when the editor is disconnected before the restart.

Presets stay with their module. They are still there when a module is loaded again
later. The same module can be loaded at two or three positions, each with its own
sounds. In Sprawl, Mnemonic, and Vestige these positions share loops and delay
tails.

## Settings

**Instrument.** Bass or guitar. Sets pitch tracking, envelope, and filter ranges of
Bordun and Schism. Click _Restart pedal_ to apply it.

**Input sensitivity.** Sets how easily the modules react to the playing, −12 to
+12 dB, for all modules together and for each one. Raise it if soft notes are
missed. Lower it if noise triggers the effect. The volume does not change.

| MODULE | AFFECTS |
|---|---|
| **Bordun** | Envelope that opens the oscillator. |
| **Sprawl** | Attack detection for the bursts on Knob 3, right side. |
| **Schism** | Envelope for filter and synth, input of the PLL, note detection for random steps. |
| **Armitage** | Note detection for Knob 4, pluck and swell. |
| **Mnemonic** | Input of the PLL, Switch 2 DOWN. |
| **Vestige** | Level at which recording starts and ends. |

The _Input_ meter shows the level for the module that is playing. The red line is
the point at which the module reacts.

## Backup

_Save backup_ stores the modules, all settings, and all presets in one file.
_Restore from file_ replaces everything on the pedal with the contents of a backup.

---

# Firmware update

Updates are installed in the editor, on the page _Firmware and backup_.

The editor leads through the update step by step:

1. **Backup.** Connect the pedal, click _Update_, then _Save backup and update_. The
   browser saves one file with your modules, settings, and presets, or asks where to
   save it.
2. **Choose pedal.** Only at the first update: click _Choose pedal_. The browser opens a
   small window. Click the entry in it, then _Connect_.
3. **Install.** Do not unplug the USB cable. The pedal is silent until it has restarted.
4. **Done.** The editor shows the installed version. Click _Finish_.

**If an update fails,** the pedal is not damaged. Hold both footswitches for 2
seconds. Both LEDs flash alternately, then the pedal waits in update mode. Start
the update again.

**From firmware 0.5 or older:** the editor cannot connect to this firmware. Click
_Update_ without connecting, hold both footswitches for 2 seconds to start update
mode, then click _Next_ and continue with step 2. The 24 presets of the old firmware
are not carried over. Firmware older than 0.5 also needs the Daisy bootloader; see
`INSTALL.md`.

**Windows:** if the list in the browser is empty, install the WinUSB driver once
with [Zadig](https://zadig.akeo.ie/).

# Troubleshooting

| PROBLEM | SOLUTION |
|---|---|
| **A knob does nothing** | The stored sound is playing. Turn the knob a little further. |
| **The sound does not match the knobs** | The stored sound is playing, see _Stored settings and knob positions_. |
| **The pedal does not appear in the browser** | Use a USB data cable, not a charging cable. Close other programs and browser tabs that use the pedal. |
| **The editor says the pedal does not answer** | The firmware is older than 1.0. Update it. |
| **A new module does not play** | Click _Restart pedal_. |
| **Bordun or Schism jump between notes** | Set the instrument to bass or guitar in the editor. Play single notes: both track one note at a time. |
| **Feedback does not stop** | Sprawl, Mnemonic: hold Footswitch 2. |
