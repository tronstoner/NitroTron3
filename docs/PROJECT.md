# DIY Digital Bass Pedal — Project Plan

## Overview

**Current work:** the unified pedal (`pedals/unified/`), one firmware with all six modules, chosen per SW3 position in the browser editor (`app/`), with its own manual (`docs/manual/`). See `UNIFIED_PEDAL_PLAN.md`. Until its release the shipping firmware stays valid: NitroTron3 v0.5 (24 presets, `README.md`, `USER_MANUAL.md`).

**The shipping firmware (NitroTron3 v0.5)**, described from here on:

A multi-mode digital effects pedal for bass guitar, built on the Electro-Smith Daisy Seed. Three independent effect modes are selectable via Switch 3. Presets are global across modes — each preset slot carries its own mode and full parameter state. Slots are organised into 3 banks of 8 (24 reachable presets, storage sized for up to 6 banks). Only the active mode runs at any time — inactive modes have zero CPU cost. Voiced for bass by default; `make INSTRUMENT=guitar` builds a guitar-voiced firmware variant (see "Instrument profile" in Current Status).

**Mode A — Bordun** (fully specced in `MODE_A_DRONE.md`)
Inspired by the Moog MoogerFooger FreqBox (MF-107). An internally generated oscillator, amplitude-controlled by an envelope follower tracking the bass input, mixed back with the dry signal. K5 right of noon is through-zero FM from the instrument. No oscillator sync.

**Mode B — Sprawl** (fully specced in `MODE_B_GRANULAR.md`)
Inspired by the Chase Bliss Mood's "micro-looper as collaborator" philosophy. Rolling buffer → grain scheduler → pitch-shifted voices → gesture-reactive tonal shaping → feedback loop. The wet output sits above the dry bass in frequency and rhythmically around it. Reuses EnvFollower, PitchTracker, MoogLadder, and wavefolder from Mode A.

**Mode C — Schism** (discovery doc in `MODE_C_DISCOVERY.md`)
Two-stage distortion → filter chain. Switchable distortion (bipolar K4: sine wavefolder / Chebyshev waveshaper, gated bit-flipper / Tube-Screamer→tube-amp overdrive, or pitch-tracked synth oscillator) and filter (Moog ladder, Grendel formant, phaser). Envelope follower modulates the filter. Reuses EnvFollower, MoogLadder, and wavefolder from Mode A.

---

## Hardware Platform

### Core Module
- **[Electro-Smith Daisy Seed 65 MB](https://electro-smith.com/products/daisy-seed)** — STM32-based DSP platform, 480 MHz, 32-bit float, 96 kHz audio
- **Memory:** 128 KB internal flash, 64 MB QSPI flash (the 65 MB variant), 512 KB SRAM
- Programmable in C++/Arduino, PureData/PlugData, or Max/MSP Gen~
- Source: **Thonk (UK)** — ships to Austria

**QSPI migration — DONE.** The firmware no longer targets the 128 KB internal flash. Since `f170770` the Makefile sets `APP_TYPE = BOOT_SRAM` (linker script `STM32H750IB_sram.lds`): the internal flash holds only the Daisy bootloader, the app image is stored in the 64 MB QSPI flash, and the bootloader copies it into the 480 KB AXI SRAM at boot — so all code executes from on-chip RAM at full speed. The binding size limit is therefore the **480 KB SRAM region**, not flash. One-time setup per Seed is `make program-boot`; after that `make program-dfu` flashes the app through the bootloader.

### Pedal PCB / Kit
- **[Hothouse DSP Pedal Kit](https://shop.clevelandmusicco.com/products/hothouse-digital-signal-processing-platform-kit)** by Cleveland Music Co.
- Provides: audio I/O buffering, power filtering, voltage regulation, noise filtering, all hardware controls pre-specced
- Includes: 6 potentiometers, 3 × 3-position toggle switches, 2 footswitches, jacks, LED
- Daisy Seed purchased separately and seated on the Hothouse PCB
- Source: **Reverb.com** (Cleveland Music Co. store) — ships to Europe

### Additional Sourcing (Austria/EU)
- Components if needed: **Musikding.de** (Germany, fast shipping to AT)

---

## Signal Chain (Mode A)

```
Input ──┬──────────────────────────────────────────────► [Mix] ──► Output
        │                                                   ▲
        └──► [Full Wave Rectify] ──► [4-pole 33Hz LP] ──► [Threshold Gate]
                                                              │
                                                           [VCA gain]
                                                              │
                                                    [PolyBLEP Oscillator]
                                                              │
                                                    [Huovilainen Ladder LP]
                                                              │
                                                           [Mix] ──────────┘
```

Full detail in `MODE_A_DRONE.md`.

---

## Multi-Mode Architecture

```cpp
switch (current_mode) {
    case MODE_DRONE:    ProcessDrone(in, out); break;
    case MODE_GRANULAR: ProcessGranular(in, out); break;
    case MODE_FREQSHIFT: ProcessFreqShift(in, out); break;
}
```

Only the active branch executes per audio block. No CPU cost for inactive modes.

---

## Global Controls

These are consistent across all modes:

| Control | Function |
|---|---|
| Switch 3 | Mode select — Bordun / Sprawl / Schism |
| Footswitch 1 | Preset navigation (see Preset System below) |
| Footswitch 2 | Bypass (true bypass via Hothouse relay). Long press: save mode |
| FS1 + FS2 short tap | Cycle bank (1 → 2 → 3 → 1) |
| FS1 + FS2 held 2 s | Enter DFU bootloader for flashing |

Switches 1–2 and knobs 1–6 are mode-specific — see each mode's spec file.

---

## Preset System

Inspired by the EHX Ring Thing UX, adapted for a two-LED, two-footswitch interface. Implementation reference: `docs/PRESET_IMPL.md`.

### Slots, banks, edit buffer

- **One global edit buffer.** Holds knobs + sw1 + sw2 + mode. Persisted to flash. Manual mode = the edit buffer with no preset loaded; manual is fully WYSIWYG, no hidden state outside presets.
- **8 stored presets per bank, 3 reachable banks** (storage sized for 6 banks). Each preset slot stores its own mode — recalling a preset can swap mode + parameters in one footswitch press.
- **Active bank** persists across power cycles. Only the active bank's slots are addressable via FS1 at any moment.

Stored in Daisy Seed onboard flash via DaisySP `PersistentStorage`.

### Navigation (Normal Mode)

**FS1 short press** cycles through: Manual → Preset 1 → … → Preset 8 → Manual → … within the active bank.

**FS1 long press** jumps directly to Manual mode from any preset, reading current hardware (knobs + SW1 + SW2 + SW3) into the edit buffer.

**FS1 + FS2 short tap** (released before the long-press threshold) cycles the active bank: 1 → 2 → 3 → 1. Both LEDs play a brief Roman-numeral burst to confirm the new bank.

Loading a saved preset copies its stored values into the edit buffer including its mode. Knob values jump immediately — no pickup mode.

**Empty (unsaved) slots** act like manual mode: hardware knob positions flow into the edit buffer. No dirty tracking — knobs write through freely. LED 1 still shows the slot number. Saving to a slot marks it as saved; subsequent loads will use the stored values.

### Bank cycling behaviour (per context)

- **Manual** — bank advances, edit buffer preserved, active preset stays 0. Only the addressable slot space changes.
- **On a saved preset** — bank advances, then the same slot number loads from the new bank (saved → loads + clears dirty; empty → manual-like, LED 1 still shows the slot number).
- **In save mode** — bank advances, save target slot number unchanged. The next FS2 long-press writes into the new bank's slot. This is the cross-bank save path.

### Dirty State (Preset Edited)

When a preset is loaded and any knob, SW1, SW2, or SW3 is moved past its threshold, the edit buffer diverges from the stored preset. This is the **dirty** state:

- **LED 2** switches from solid on to a **rapid flash** pattern.
- The stored preset slot is not modified — only the edit buffer changes.

While dirty:
- **FS1 short press** → **reloads the current preset**, reverting the edit buffer to the stored values. LED 2 returns to solid.
- **FS1 short press** does **not** cycle while dirty. Reload first, then press again to cycle.

SW3 dirty marking detects **physical movement** of the switch, not a mismatch between the loaded preset's stored mode and the SW3 position. Loading a Mode B preset while SW3 sits at Mode A is fine — only an actual switch flip marks dirty.

### LED Preset Indication (LED 1)

LED 1 indicates the active preset using a Roman-numeral-inspired encoding: **I** (short blink), **V** (long blink).

| State | Symbol | LED 1 pattern |
|---|---|---|
| Manual (no preset) | — | Off |
| Preset 1 | I | short |
| Preset 2 | II | short, short |
| Preset 3 | III | short, short, short |
| Preset 4 | IV | short, long |
| Preset 5 | V | long |
| Preset 6 | VI | long, short |
| Preset 7 | VII | long, short, short |
| Preset 8 | VIII | long, short, short, short |

Default timing (source of truth: `docs/ux-demo.html`, mirrored in `pedals/nitrotron3/constants.h`):

| Constant | Value | Description |
|---|---|---|
| I (short) on | 150 ms | Short blink duration |
| V (long) on | 950 ms | Long blink duration |
| Element gap | 200 ms | Gap between symbols |
| Repeat gap | 700 ms | Gap before pattern repeats |
| Dirty flash | 50/50 ms | On/off time for dirty indicator (LED 2) |
| Save mode blink | 150/150 ms | On/off time for save mode (LED 2) |
| Save confirm burst | 75/75 ms for 500 ms | Rapid flash after save confirmed (LED 2) |
| Long press threshold | 700 ms | FS1/FS2 long press detection |
| Both-FS bootloader hold | 2000 ms | Both FS held to enter DFU |
| Bank burst total | 1200 ms | Total time for the bank-switch indicator |
| Bank burst gap | 150 ms | Pause between bank-burst pulses |
| Bank burst flicker | 20 ms | On/off chunk inside each bank-burst pulse |
| Bank burst trailing hold | 400 ms | Pause after burst, before LEDs return to normal |

### Bank-switch burst (both LEDs)

When the user cycles banks, both LEDs play a one-shot Roman-numeral burst for the new bank number, then yield back to normal LED state (LED 1 preset blink, LED 2 bypass/dirty/save).

- **Both LEDs in sync** — visually distinct from LED 1's solo preset blink and LED 2's solo state indicators.
- **Each pulse is internal fast flicker** — deterministic 20 ms on/off chunks throughout the pulse, reading visually distinct from a clean pulse.
- **Fixed total burst time, 1.2 s.** Bank 1 = one 1200 ms pulse; bank 2 = two 525 ms pulses + 150 ms gap; bank 3 = three 300 ms pulses + 2 × 150 ms gaps. Pulse count alone differentiates banks 1–3 (I/V duration distinction is dropped — going beyond 3 banks would need it back).

### Save Mode

**FS2 long press** → enters save mode.

- **Target slot is pre-selected** to the currently loaded preset (or 1 from manual).
- **LED 2** blinks fast (distinct from the dirty-state flash) to indicate save mode.
- **LED 1** shows the target slot's blink pattern.

While in save mode:
- **FS1 short press** → cycles target slot (1 → … → 8 → 1).
- **FS1 + FS2 short tap** → cycles bank. Target slot unchanged; the save will land in the new bank's slot.
- **FS2 long press** → **confirms save**. Edit buffer is written to the selected bank/slot. LED 2 flashes rapidly for ~500 ms. Returns to normal mode (preset now clean).
- **FS2 short press** → **cancels save**.

The edit buffer captures its current mode at save time, so the stored slot carries the active mode.

### Mode Switching (SW3)

SW3 is a soft control, treated uniformly with SW1 and SW2:
- **Manual:** SW3 movement updates the edit buffer's stored mode and the active audio mode immediately.
- **On a saved preset:** SW3 movement marks the preset dirty and the audio mode follows SW3. FS1 short reverts to the preset (including its stored mode).

There is no per-mode state preservation any more — there is only one global edit buffer.

### Power Cycle Behavior

On boot, the pedal restores: active bank, active preset, dirty flag, full edit buffer (including mode). Returns exactly to where the user left off.

**Persistence policy:** discrete navigation events (preset cycle, bank cycle, jump to manual, SW3 move, knob/switch movement) arm a debounced auto-save. After 2 s of inactivity the state is written to flash. No changes → no flash writes. Save-confirm (FS2 long) writes immediately.

**Migration:** if flash holds the old per-mode layout (version 2), it's migrated on boot — each mode's 8 presets become bank 1/2/3 slots, with each slot's stored mode set to its source mode. Existing presets are preserved.

**First boot (factory state):** edit buffer reads current hardware (knobs + SW1 + SW2 + SW3). All preset slots in all banks remain empty.

### Knob Behavior

- **On preset load:** values jump immediately to stored values. Knobs are then "frozen" (not live) — the edit buffer holds the loaded value and ignores hardware until the user moves a knob past `KNOB_DIRTY_THRESHOLD` (2 % of travel). Once moved, the knob takes over and the edit buffer tracks hardware at full ADC resolution.
- **Manual mode on startup:** when no preset is loaded (`active_preset == 0`), the deferred boot snapshot adopts the full physical control set — all knob positions (marked live immediately, no wiggle-past-threshold needed) plus SW1, SW2, and SW3/mode — so anything moved while the pedal was off takes effect at once (fully WYSIWYG). A loaded preset still freezes/restores its stored values.

### Bootloader Entry

**Hold both FS1 and FS2 simultaneously for 2 seconds.** The audio + ADC stop, both LEDs alternate at 75 ms per phase for 1.2 s as visible confirmation, then DFU is entered.

The FS1-alone bootloader path is dropped — it was too easy to trigger by accident while preset-cycling. Only the both-FS hold counts now.

---

## Gain Staging

- **Input:** Hothouse input buffer handles instrument-level signals (passive and active bass) — biases and scales to Daisy Seed ADC range (0–3.3 V). No hardware trim required.
- **Output:** Buffered back to instrument level by Hothouse output stage.
- **Internal balance:** Per-mode, calibrated by ear and committed as compile-time constants in `pedals/nitrotron3/constants.h`.

---

## Current Status

- **Stage 0** — DONE. Hardware confirmed, clean passthrough works.
- **Stage 1** — DONE. MoogOsc class (parabolic + PolyBLEP, saw/tri/square).
- **Stage 2** — DONE. Huovilainen ladder filter with per-stage tanh saturation.
- **Stage 3** — DONE. Pitch controls: K1=semitone (12 steps), K2=octave (C-1–C5), K3=fine tune (±50 cents).
- **Stage 4** — DONE. Envelope follower (Moog topology, no gate) + VCA (with a static env→VCA downward expander, `ENV_VCA_EXP_THRESH`/`_RATIO`, so a rig's noise floor can't open the VCA or smear note-offs — shared with the Mode C synth voice) + equal-power dry/wet mix. All 6 knobs wired. Mode A is fully playable. (K5 originally a second oscillator; reworked — see "K5 voice engine" below.)
- **Pitch tracking** — DONE. YIN algorithm with 4x decimation, anti-alias LP at 400 Hz. Three drone sub-modes on Switch 2: fixed pitch, octave-locked tracking, direct tracking. Continuous/unrounded pitch output (follows bends/microtonal). Octave-locked fold boundary fixed at G# (one semitone below A, `TRACKING_FOLD_NOTE`) so a played A doesn't straddle the wrap; stateless fold; all three sub-modes octave-aligned (A3 at K1/K2 noon for a played A). See `PITCH_TRACKING.md`.
- **K5 voice engine + K4 bipolar filter (v0.3.1)** — DONE. K5 retired the second oscillator for a bipolar per-waveform voice knob: CW = audio-rate through-zero FM from the input (`synth_osc_a.h` / `DroneOsc`), CCW = saw unison cloud / triangle just-intonation ensemble / square PWM. K4 became a bipolar filter: Moog ladder low-pass with rising drive toward CCW, a 2-pole high-pass (`mode_a_hpf.h`) thinning toward CW (triangle keeps CCW cutoff + CW wavefold). Full design in `MODE_A_DISCOVERY.md`.
- **Wavefolding** — DONE. Triangle mode: K4 noon→CW applies wavefolding. Envelope subtly modulates fold amount and filter cutoff for dynamic response.
- **Per-waveform gains** — DONE. Independent level trim for saw/tri/square in constants.h.
- **Serial logging** — DONE. `StartLog(false)` + raw knob values printed every ~2 s from main loop using `FLT_FMT3` macros. Safe: no printing from audio callback.
- **Tuning mode** — DROPPED. Originally planned as an in-pedal page-based tuning UI; in practice ear-tuning against `pedals/nitrotron3/constants.h` (with optional serial readouts when wanted) has been enough.
- **Mode B spec** — DONE. Sprawl fully specced in `MODE_B_GRANULAR.md`.
- **Knob remap** — DONE. Measured physical range 0.000–0.968, calibrated `RemapKnob()` with named constants.
- **Preset system** — DONE. Verified on hardware (P.6 listening pass passed). Global model: one edit buffer (knobs + sw1 + sw2 + mode), 3 banks × 8 slots (storage sized for 6), each slot carries its own mode. FS1 cycles within the active bank; FS1+FS2 short tap cycles banks (Roman-numeral burst on both LEDs confirms the new bank); FS2 long enters save mode (banks can also be cycled inside save mode for cross-bank saves). SW3 is a soft control uniform with SW1/SW2 — moves on a saved preset mark dirty by physical movement. FS1+FS2 held 2 s enters DFU (alternating LED burst); FS1-alone bootloader path dropped. Debounced auto-save (2 s after last edit; no-change → no flash write). One-shot v2 → v3 migration preserves existing per-mode presets into banks 1/2/3. Implementation reference in `docs/PRESET_IMPL.md`; planning history in `docs/PRESET_GLOBAL_PLAN.md`.
- **Stage 6** — DONE. Multi-mode scaffold: Switch 3 dispatches `ProcessDrone()` / `ProcessGranular()` / `ProcessFreqShift()`. Modes B and C are dry passthrough stubs. Bypass handled once in `AudioCallback`, mode functions only run when active. Pitch tracker conditional on Mode A.
- **Mode B (Sprawl)** — IN PROGRESS. Granular engine: ring buffer (8 s SDRAM), grain scheduler, 8 voices, Hann windowing, texture shaper (decimator/wavefolder bipolar on SW1 UP, zoned digital glitch on MID — bipolar K4, XOR CCW / bit-rotate CW, ringmod on DOWN), wet HPF 120 Hz, equal-power mix. Knob layout: K1=harmony/shift (meaning follows SW2), K2=buffer range bipolar (noon = direct-texture passthrough; magnitude = range + timescale; sign = grain playback direction, CW forward / CCW backward), K3=character bipolar (noon = coherent stream, CCW = long/slow smear cloud that leans on the deep buffer, CW = glitch), K4=texture amount, **K5=reverb/feedback bipolar** (CCW=Clouds reverb, center=off, CW=feedback up to `FEEDBACK_MAX`=2.0, tanh-saturated + ducked), K6=mix. **SW2 harmony / shift**: UP = fixed interval (K1 ±12 semi), MID = harmonic cloud (K1 spans ±36 semi scan), DOWN = **Bode SSB frequency shifter** on the wet bus, inside the feedback loop so each pass cascades the shift — 8-stage Hilbert IIR pair + quadrature osc, K1 bipolar with ±2% deadzone, exponential taper, ±1 kHz at full deflection (grain buffer-read pitch forced to unison in this sub-mode). **Feedback path**: tanh saturator (`FB_SAT_DRIVE = 8`) brings distortion in earlier and self-limits peak level; build-up ducker (slow-attack/slow-release env on prev_wet pulls feedback gain down 1:∞ above a threshold so the loop simmers down between gestures); on-play ducker (dry-env, instant attack / 400 ms release, max 50 % GR) makes space for transients while playing. Direct-texture mode (K2 noon): grain engine bypassed, input→texture shaper, K3=micro-stutter. **Wet-path reverb**: Clouds FDN (vendored from MI, MIT), 32 kHz internal via polyphase 48↔32 resampler, mono in / stereo out (collapsed to mono at mix for future stereo upgrade), reverb tail does not feed ring buffer.
- **Mode C (Schism)** — IN PROGRESS. C.1–C.6 DONE: K5 is a bipolar pre-filter drive (CCW attenuate ~−12 dB, noon unity, CW up to 8× — universal across all SW2 modes). **K4 is bipolar around noon (noon = clean dry) for SW1=UP and SW1=MID.** SW1=UP: CW half = sine wavefolder (`SINEFOLD_DRIVE_MAX`/`COMP_AT_MAX`), CCW half = Chebyshev waveshaper (octave-up / metallic harmonic generator, `MODE_C_CHEBY_H2..H5`, fed by a 2-pole pre-shaper LP `MODE_C_CHEBY_LP_HZ` so T2 makes a clean octave — the Octavia trick; DC at x=0 subtracted out). SW1=MID: CW half = **gated bit-flipper** (XOR of a chosen Q15 bit; K4 sweeps the bit position 0→`MODE_C_BITCRUSH_MAX_BIT`(15); env-gated with 1 ms click-free ramp; 16-entry per-bit loudness-comp table `MODE_C_BITCRUSH_COMP_TABLE`), CCW half = **Tube-Screamer→tube-amp overdrive**: pre-clip HPF (`MODE_C_OD_HP_HZ`) → pedal saturation stage → a touch of low-passed clean for body (`MODE_C_OD_CLEAN_MIX`/`_CLEAN_LP_HZ`) → amp saturation stage. Both stages share one symmetric primitive `Saturate()` (clamped cubic `x − x³/3`, ±2/3; rational `x/(1+|x|)` a one-line alt), asymmetry only via per-stage bias offset (`MODE_C_OD_BIAS`/`_AMP_BIAS`). K4-CCW is a staged master gain: pedal ramps first (curved `MODE_C_OD_K4_CURVE`) to `MODE_C_OD_DRIVE_MAX`, amp holds at unity until `MODE_C_OD_AMP_KNEE` then ramps to `MODE_C_OD_AMP_DRIVE` over the top. No in-stage dry/wet (clean = K6); output makeup curves from a boost at noon (`MODE_C_OD_COMP_AT_NOON`, matches clean level) to a cut at full CCW (`MODE_C_OD_COMP_AT_MAX`). SW1=DOWN: pitch-tracked synth oscillator (full-range K4 saw↔rect morph, raw-env VCA pre-filter; the env runs through the shared static downward expander `ENV_VCA_EXP_THRESH`/`_RATIO` so the noise floor can't trigger the voice or smear note-offs). Moog ladder under SW2=UP using `MoogLadderV2` (single input saturator post-feedback, no per-stage tanh darkening; k-cutoff cross-comp for consistent self-osc; (1+res) input level comp; +0.05 asymmetric DC bias for transistor-flavored even harmonics) — K1 cutoff (`MapCutoffModeC`, 20 Hz–8 kHz exp), K2 sqrt-curved resonance up to self-osc, K3 bipolar env-to-cutoff with passive-bass ×10 normalization, deepened sweep (`MODE_C_ENV_MOD_RANGE = 420`) and a response curve (`MODE_C_K3_CURVE = 2.0`, fine near noon / coarse toward the extremes, endpoints fixed), 10 kHz top clamp and a 20 Hz floor (`MODE_C_CUTOFF_MIN_HZ`) so the K1-CCW / K3-CW corner shuts fully. **Audio-rate cutoff self-FM** on the Moog: K5 from `MODE_C_MOOG_FM_START`(0.4, a touch before noon) up to full CW fades in modulation of the ladder cutoff by the filter input (`mod_cutoff *= 1 + depth·amt·in`, `MODE_C_MOOG_FM_DEPTH = 1.5`), splattering sidebands around the resonant peak; clamped to [MIN,MAX] Hz, Moog only. Phaser under SW2=DOWN (`phaser.h`) — 6-stage allpass, per-stage detune (`PHASER_STAGE_SPREAD`), tanh-saturated feedback loop up to bounded self-osc (`PHASER_FB_MAX = 0.98`); K1 notch centre, K2 feedback, K3 bipolar LFO rate + shape (CCW triangle / CW sample-and-hold, centre = static). Provisional, still hunting for a final third filter (Plague Bearer modelled but not kept — see `docs/MODE_C_DISCOVERY.md`). Grendel formant filter under SW2=MID — 4 parallel RBJ BPF biquads, vowel path oo→oh→ah→eh→ee (CCW dark/closed → CW bright/open), K1 path, K2 size (mouth scale, ×0.5 → ×1.6), K3 bipolar env coupled on path *and* size (block-rate coef updates) — CCW K3 opens path toward ee + tightens size, CW K3 closes toward oo + opens size (±20% size swing at full K3 + hard pluck). Uses its own 400 ms slow-swell env smoother regardless of K3 sign (snap shape reserved for the ladder). Mode A's `MoogLadder` is intentionally untouched (signed off). Per-filter input pads (×0.3 for Moog, Grendel, and phaser) put the filters in their clean sweet zone at K5 noon, with small per-filter post-filter makeup gains (`MODE_C_{MOOG,GRENDEL,PHASER}_MAKEUP = 1.4`) lifting the wet floor without fully compensating the pad (K5 keeps its level + filter-drive double duty). Post-filter signal chain: pre-limit lift `MODE_C_POST_FILTER_GAIN = 1.3` so quieter notes engage the limiter cleanly, then `PeakLimiter` with 2-band split at 160 Hz (LF preserved so bass fundamentals don't duck under HF resonance peaks; HF soft-knee limited with "warmth-when-working" tanh blend that only blooms while the limiter is reducing gain). The amp-env VCA (`wet *= env_val * MODE_C_VCA_GAIN`) is **currently commented out** in `ProcessFreqShift` (auditioning the wet path without env-driven amplitude shaping); the SW1=DOWN synth path keeps its own raw-env VCA. The ladder filter env reads an asymmetric A/R smoother on the shared env (`MODE_C_FILTER_ENV_RELEASE_MS = 150` at noon, shortening toward `RELEASE_MIN_MS = 40` further CW; `ATTACK_MS = 600` constant swell — K3-sign-dependent shape: peak follower CW, slow rise CCW) so cutoff sweeps don't twitch on transients. Grendel uses its own dedicated slow-swell smoother (`MODE_C_GRENDEL_ENV_ATTACK_MS = 400`, instant snap-back) regardless of K3 sign — formant motion always breathes, never snaps.
- **Instrument profile (guitar build)** — DONE (wiring; tuning pending). `make INSTRUMENT=guitar` compiles a guitar-voiced firmware variant. The pitch tracker is retuned via the `TRACK_*` profile block in `constants.h` (2x decimation → 24 kHz analysis rate, 1.2 kHz fundamental-isolation LP, lag range ≈67–1043 Hz, parabolic sub-lag interpolation — off for bass, so the bass output is unchanged), plus guitar values for six voicing constants: `ENV_LP_CUTOFF_HZ`, `MODE_A_FM_LP_HZ`, `MODE_C_CHEBY_LP_HZ`, `MODE_C_OD_HP_HZ`, `MODE_C_LIMIT_SPLIT_HZ`, `WET_HPF_FREQ`. The default (bass) build is byte-identical to the pre-profile firmware. GUITAR values are untested starting brackets — ear-tune with a guitar on hand. Profile switches rebuild automatically (stamp file `build/.buildprofile`). Details in `PITCH_TRACKING.md`.
- **Image size — comfortable** (measured 2026-07-26). The old "FLASH at ~97%" figure was against the 128 KB internal flash and is obsolete: `f170770` moved the build to `APP_TYPE = BOOT_SRAM`, so the app runs from the 480 KB AXI SRAM (see "QSPI migration" above). Current usage: **SRAM 146.6 KB / 480 KB = 29.8 %** (bass; guitar variant 146.8 KB = 29.9 %), DTCMRAM 46.5 KB / 128 KB = 36.3 %, RAM_D2_DMA 16.3 KB / 32 KB = 51.0 %, SDRAM 1 532 KB / 64 MB = 2.3 %, internal flash 0 %. No size pressure on any region. Per-block code/CPU/memory breakdown in `DSP_INVENTORY.md`.
- **Cleanup (deferred)** — the retired Mode B probabilistic micro-stutter path is still in the source as dead code (`if (false)` block in `NitroTron3.cpp` ~878–995, plus `StutterVoice`, its globals and the four param locals around line 674). Map-verified 2026-07-20: compiler + `--gc-sections` already strip all of it (every `stutter_*` symbol in "Discarded input sections", 0 B FLASH / 0 B RAM), so deleting is source hygiene only — do it on a quiet pass; the `.bin` should stay byte-identical. Not to be confused with the live grain-engine stutter (`GRAIN_STUTTER_*`), which stays.
- **Web firmware updater** — DONE (page built; Pages not yet enabled). Browser-based flasher at `docs/updater/` — WebUSB → STM32 ROM DFU bootloader, firmware served same-origin via `firmware/manifest.json` (GitHub release assets have no CORS), sha256-verified, local-`.bin` fallback, styled after nitromahalia.net. Deployed by `.github/workflows/deploy-pages.yml` (publishes `docs/` on push to `main`; one-time setup: Settings → Pages → Source: GitHub Actions). Full notes in `WEB_UPDATER.md`; release skill needs a manifest-update step when next touched.
- **Next** — Current work is the unified pedal (`UNIFIED_PEDAL_PLAN.md`): slices 1 and 3 to 7 are built and tested on the computer, the first hardware test is running, and one bypass state for the whole pedal is being built. Open for the shipping firmware (NitroTron3 v0.5): Mode C: tune the bit-flipper per-bit loudness-comp table, the Chebyshev harmonic mix, the Moog self-FM depth, and the filter-env A/R times on hardware; decide whether to re-enable the amp-env VCA; settle the SW2=DOWN slot (the phaser is provisional). All gated on pedal access. Guitar profile: ear-tune the GUITAR values (gated on a guitar on hand). Web updater: set Pages source to GitHub Actions (Settings → Pages), merge to `main`. Pitch tracking improvements still deferred.

## Staged Development Timeline

Small iterations. Each stage produces a working, testable artifact.

### Stage 0 — Hardware bring-up ✓
Flash Hothouse blink example. Confirm clean audio passthrough with bass → Daisy → amp. No DSP. Proves the hardware before any original code.

### Stage 1 — Oscillator ✓
MoogOsc class (parabolic waveshaper + PolyBLEP). Fixed 110 Hz pitch, output to both channels. Knobs control oscillator character for ear-tuning. Waveform toggle wired.

### Stage 2 — Huovilainen ladder filter ✓
Ladder filter on oscillator output. K4 controls cutoff (exponential). Drive and cutoff offset from compile-time constants. Per-stage tanh saturation for Moog warmth. (Later reworked into the bipolar K4 low-pass/high-pass filter — see the staging log above.)

### Stage 3 — Pitch controls ✓
K1=semitone (12 quantized steps, C–B), K2=octave (7 positions, C-1–C5), K3=fine tune (±50 cents continuous). Oscillator plays selectable pitches through the ladder filter.

### Stage 4 — Envelope follower + VCA + mix + tracking + wavefold ✓
Envelope follower (Moog topology, no gate) + VCA + equal-power mix. Three drone sub-modes (Switch 2): fixed pitch, octave-locked tracking, direct tracking. YIN pitch tracker with 4x decimation. Wavefolding on triangle (K4 noon→CW). Envelope modulates filter cutoff and fold amount. Per-waveform gain constants. All 6 knobs + Switch 1/2 wired. Mode A is fully playable. (K5 voice engine and the K4 bipolar filter / octave-fold refinements landed later — see the staging log above.)

### Stage 5 — Preset system ✓
Original per-mode model first, then migrated to a global model: one edit buffer (knobs + sw1 + sw2 + mode), 3 banks × 8 slots (storage sized for 6), each slot carries its own mode. Audio callback reads from the edit buffer, not hardware. FS1 cycles slots within the active bank, FS2 toggles bypass / enters save mode, FS1+FS2 short tap cycles banks (Roman-numeral burst on both LEDs), FS1+FS2 held 2 s enters DFU. SW3 is a soft control — moves it on a saved preset mark dirty. Debounced auto-save (2 s after last edit) replaces the original 30 s interval. One-shot v2 → v3 migration preserves existing per-mode presets.

### Stage 6 — Multi-mode scaffold ✓
Switch 3 dispatches to `ProcessDrone()`, `ProcessGranular()`, `ProcessFreqShift()`. Modes B and C are dry passthrough stubs. Bypass handled once in `AudioCallback`. Pitch tracker runs only in Mode A. Architecture ready for mode implementation.

### Stage 7 — Enclosure
Drill the kit enclosure and label.

### Deferred
- **Mode B direct-texture mode** — DONE. K2 noon bypasses grain engine, K3 = micro-stutter.
- **Mode C** — Schism: implement per `MODE_C_DISCOVERY.md`

---

## Development & Testing Strategy

### Phase 1 — Mac Prototype (JUCE), optional
DSP core as a JUCE `AudioProcessor` plugin. Run as AU/VST in Reaper. Tune constants in a GUI with exact value readouts before touching hardware. Useful for early iteration on oscillator character and filter tone.

### Phase 2 — Hardware
Port to Daisy. Final tuning happens by ear against real hardware and bass, with values committed back into `pedals/nitrotron3/constants.h`.

### Phase 3 — Enclosure
Drill, paint, label.

### DSP Implementation Order (within Mode A)
1. PolyBLEP oscillator (Stage 1)
2. Huovilainen ladder filter (Stage 2)
3. Moog envelope follower (Stage 3)
4. Mix and gain staging (Stage 3–4)
5. Control layer + preset layer (Stage 4–5)
6. Multi-mode scaffold (Stage 6)

---

## Key Technical References

- **Huovilainen ladder filter model** — Antti Huovilainen, "Non-linear Digital Implementation of the Moog Ladder Filter" (DAFx 2004)
- **PolyBLEP anti-aliasing** — Välimäki & Pakarinen, standard implementation widely documented
- **Moog envelope follower topology** — full wave rectifier + 4-pole 33 Hz LP, consistent across MF-101, MF-102 per circuit traces
- **Moog oscillator fundamental weight** — parabolic ramp from capacitor charging physics; see `MODE_A_DRONE.md` for modeling approach
- **DaisySP library** — https://github.com/electro-smith/DaisySP
- **Hothouse kit** — https://clevelandmusicco.com/hothouse-diy-digital-signal-processing-platform-kit/
- **Daisy Seed** — https://www.thonk.co.uk/shop/electrosmith-daisy-seed/

---

## Document Map

Complete index of everything under `docs/` (plus the two root-level entry
points). Each entry is marked **current** (trust it as a reference) or
**historical** (kept for context; the code has moved on — the doc's own header
banner says how). Keep this list complete: a doc that isn't listed here is a doc
nobody will find.

- `WORKING_PHASES.md` — **current.** How agents recognise the development phase
  (Concept / Research / Planning / Tuning / Studio / Bug / Lock-in / Docs) and
  what they do and don't do in each; mandatory reading (AGENTS.md).
- `IDEAS.md` — running notepad of platform / product-direction ideas (module
  interchangeability, UI surface economy, one-module firmwares + presets, the
  footswitch budget). Provisional by definition — nothing there is decided until
  it lands in `ARCHITECTURE.md`, a module spec, or a decision log.

### Entry points

- `AGENTS.md` (repo root) — **current.** AI agent entry point; routes to the right doc per task. `CLAUDE.md` just includes it.
- `agents-instructions.md` (repo root) — **current.** Hard rules for agent behaviour: git, documentation, decision-making.
- `DESIGN_PHILOSOPHY.md` — **current.** The builder's design and collaboration rules, read before any work: the ear decides, no precautionary audio processing, sacrosanct paths, nothing hidden, discuss before building, tuning and rhythm principles, and §12 touch env (the standard envelope model).
- `README.md` (repo root) — **current.** Overview of 1.0: modules, editor, installing, building. Controls: `manual/manual.md`.
- `PROJECT.md` — **current.** This file. Top-level plan, hardware, staging timeline, preset system, current status.

### Architecture & platform

- `UNIFIED_PEDAL_PLAN.md` — **current (plan; slices 1 and 3 to 7 built and tested on the computer, first hardware test running; § "First test on the pedal").** One firmware with all six modules, chosen per SW3 slot in a browser app that also explains the modules, updates the firmware and manages presets: feasibility numbers, storage, app views, slices.
- `../app/` — **current (slice 4 of `UNIFIED_PEDAL_PLAN.md`).** The browser editor (Svelte + TypeScript, built with deno into `docs/editor/`, not committed). Texts, values, colours and example sounds per module: `app/src/modules/*.ts`. `task editor` shows it, `task editor-test` runs its tests.
- `BETA_TESTING.md` — **current.** Notes for the testers of the 1.0 beta: what to try, known points, reporting.
- `manual/manual.md` — **current.** User manual of firmware 1.0 (the unified pedal), text by hand; control tables, symbols and pictures come from the editor (`app/manual.ts`), so the two always match. `make manual-v1` writes `manual/USER_MANUAL.md` + `.pdf`. Replaces `USER_MANUAL.md` (firmware up to 0.5) at the release.
- `EXAMPLE_SOUNDS.md` — **current (drafts, not tuned by ear).** 18 named example sounds, three per module, to choose from in the browser editor.
- `mockups/editor.html` — **historical (replaced by `app/`).** Clickable mockup of the browser editor (step 2 of `UNIFIED_PEDAL_PLAN.md`); nothing in it talks to a pedal, texts are drafts.
- `NITROLAB.md` — **current.** The NitroLab test-bench pedal: working method (one main module on SW3 UP, variation / breakout discovery slots with sweepable controls, overload switch-off) and the current slot assignment.
- `ARMITAGE_ROADMAP.md` — **current.** Roadmap to Armitage milestone 1: benches (SW3), FM done, wavetable control simplification, Bench 3 decisions, port to Bench 1, catalogue of parked ideas.
- `DEV_INTERFACE.md` — **current (concept, not built).** Local dev interface: devtool (Python) owns the pedal's USB serial, serves a page on localhost (log, live constants from a registry built from the constants files, flash button, changes file `tune/changes.json` for the agent to apply).
- `ARCHITECTURE.md` — **current.** (Includes the nitrotron3m prototype: NitroTron3 carved onto the Module system, migration step 6.) Multi-pedal platform layout: `core/` blocks vs `pedals/<name>/` bundles, the `PEDAL=` selector, the block/module/mode/shell vocabulary, and the Module-interface migration.
- `DSP_INVENTORY.md` — **current.** Measured inventory of every implemented DSP block: code size, CPU cost (host benchmark + M7 instruction counts + libm census), memory footprint, and per-mode budget estimates.
- `ROADMAP_V1.md` — **current.** Collected ideas for the road to v1, sorted into standalone increments.

### Mode references (as-built)

- `MODE_A_DRONE.md` — **partly historical.** Original Mode A (Bordun) spec. The oscillator / ladder / envelope DSP detail is still accurate; the *controls* have moved on — see `MODE_A_DISCOVERY.md` for the as-built K4/K5/tracking design.
- `MODE_A_DISCOVERY.md` — **current.** As-built design record for the Mode A K5 voice engine, bipolar K4 filter, and octave-locked tracking.
- `MODE_B_GRANULAR.md` — **current.** Mode B (Sprawl) spec, reflecting shipped behaviour: rolling buffer, grain scheduler, texture shaper, feedback bus, controls.
- `MODE_B_TEXTURE_IDEAS.md` — **current.** Design of the SW1=MIDDLE event-driven digital glitch, plus texture ideas not yet built.
- `MODE_C_POG_DISCOVERY.md` — **current.** The ERB-PS2 POG octave engine in SW1=MID / K4-CCW: method, references, tuning.
- `MODE_C_DISCOVERY.md` — **historical.** Mode C (Schism) original discovery notes. The SW1 drive → SW2 filter → mix architecture shipped, but SW2=DOWN is no longer Plague Bearer and many values shifted by ear.
- `PITCH_TRACKING.md` — **current.** YIN tracker: research, algorithm comparison, signal conditioning, the `TRACK_*` bass/guitar instrument profiles.

### Preset system

- `HARNESS_CONCEPT.md` — **current (concept).** One harness for all modules: FS1 per module, two presets per mode via both footswitches, scenes, LED rules. Preset part on trial in ChronoTron3; the rest is not built.
- `PRESET_IMPL.md` — **current.** As-built reference for the preset system.
- `PRESET_GLOBAL_PLAN.md` — **historical.** The per-mode → global+banks migration plan, with notes on where the implementation diverged.
- `PROJECT.md` § Preset System — **current.** The behavioural spec (above in this file).

### Firmware distribution

- `WEB_UPDATER.md` — **current.** Browser-based firmware updater at `docs/updater/`: architecture, publishing, release-process addition.
- `USER_MANUAL.md` / `USER_MANUAL.pdf` — **current.** End-user manual. The PDF is generated by `make manual` (pandoc + weasyprint); do not hand-edit it.

### Historical / superseded

Kept deliberately — they record why something was tried and dropped. Do not read
any of these as current behaviour.

- `MODE_B_DISCOVERY.md` — bipolar K2/K3 redesign plan; shipped with divergences.
- `MODE_B_IMPL.md` — original Mode B staging plan, largely superseded.
- `MODE_B_REVERB_TASK.md` — completed task doc for the Clouds wet-path reverb.
- `MODE_C_PHASER_PLAN.md` — the 3-band BPF plan for SW2=DOWN; as-built is a 6-stage allpass phaser instead.
- `plague-bearer-daisy-handover.md` — Plague Bearer filter emulation handover; modelled, never kept.
- `MULTI_DIP_POSTMORTEM.md` — multi-dip YIN pseudo-polyphonic tracking, abandoned 2026-07-21. Establishes the "no per-note poly tracking" boundary.
- `STUTTER_SPEC.md` — behavioural spec for the retired `StutterVoice` engine.
- `STUTTER_IMPLEMENTATION_NOTES.md` — crackle-free stutter debugging notes from the same engine. Still useful reading on click-free windowing.

### Next pedal — ChronoTron3 (in progress)

- `ChronoTron3/IMPLEMENTATION_PLAN.md` — stage-1 implementation plan for the ChronoTron3 bundle.
- `ChronoTron3/DESIGN_DECISIONS.md` — decision log + hard guardrails (G1–G10) + wrong-paths/lessons for the ChronoTron3 modules; read before changing a settled area.
- `ChronoTron3/CONTROLS.md` — as-built control layout for all three modules (*vestige* / *mnemonic* / *sprawl*), plus *armitage*'s last layout kept as the archived record.
- `ChronoTron3/sprawl-port-plan.md` — plan + firmware-translation notes for porting NitroTron3's Mode B (*Sprawl*) onto the Module interface as the SW3-DOWN slot (replaces *armitage*); lists the deliberate deviations (trail bypass, agnostic tracker profile, SW1-MID tape/BBD colour swap, ReadFrac incident).
- `ChronoTron3/dynamic-looper-concept.md` — working spec for the grain-based dynamic looper module (*vestige*).
- `ChronoTron3/vestige-onward-rework-plan.md` — **plan (not implemented)** for re-specing *vestige* along Chase Bliss Onward lines: one master time base (K2 / tap tempo) that capture length, quantisation and the error engine all derive from; freeze becomes a hard mode on SW1-DOWN instead of a K3 blend; frippertronics and the K1 voice count retired. Includes what the Onward manual documents vs what we choose ourselves, and a 7-stage increment plan.
- `ChronoTron3/vestige-freeze-and-cpu-plan.md` — **plan for review (not implemented)**: which controls reach the freeze side (SW1 DOWN) today and a proposal for the omitted ones (Onward-style SIZE / SUSTAIN / errors as blips / rhythm on T), plus the playback CPU audit (400 MHz clock, SDRAM row misses, I-cache conflicts) and a staged, bit-identical-first optimisation plan.
- `ChronoTron3/vestige-rework-plan.md` — *vestige* rework/discovery notes. **§2.0 is the as-built reference for the multiband granular freeze** (unified K3 engine, coprime-scan phasing, adaptive up-to-5 band count, filterbank). `ChronoTron3/freeze-research.md` — cited EHX-Freeze recreation research behind it.
- `ChronoTron3/impulse resonator - armitage/ARMITAGE_ARCHIVED.md` — **archive record for *armitage*** (shelved 2026-09-14, `6e0afbb`; source kept on disk, unwired): why it was shelved (the voice landed, the *response* did not), exactly what is on disk, the three shell edits that bring it back, and the constraints a revival still has to honour. Read before reviving *or* deleting it.
- `ChronoTron3/impulse resonator - armitage/IMPULSE_SYNTH_SPEC.md` — working spec (design intent) for the impulse-resonator synth module (*armitage*, archived), with `saturation.py` / `validate.py` alongside it.
- `ChronoTron3/impulse resonator - armitage/ARMITAGE_AS_BUILT.md` — **as-built reference for *armitage*** (archived module; still accurate) (read first for anything touching note detection / triggering / voicing): the chord-detection pipeline (filterbank → onset → settle → snapshot → sub-harmonic fundamental filter), HPF onset detection (separate from the gate), the excitation-envelope guardrail, nearest-note voice-leading + linear fixed-time portamento (K4), audio-rate + per-voice declicking, and the resonator/FM/drive voice — plus a "directions parked" section (auto-voicing dead-end, pitch-shift/POG path for density). Explains the model + the hard-won gotchas; values live in `armitage_constants.h`.
- `ChronoTron3/mnemonic-concept.md` — working spec for the tap-tempo tape/BBD delay module (*mnemonic*): varispeed core, feedback→oscillation, in-loop tone/EQ/degrade, hold/loop, tape gestures.
- `ChronoTron3/mnemonic-impl-plan.md` — staged (M0–M9) implementation plan for *mnemonic*, with firmware-translation notes and a reuse map.

### Generators, demos, assets

Not prose — but they are source of truth for things the docs describe.

- `ux-demo.html` — **source of truth** for the preset-system LED/footswitch timing constants mirrored in `pedals/nitrotron3/constants.h`.
- `mode-b-engines.html` — Mode B audio-engine prototype/demo.
- `gen_layout_svg.py` — generates the per-mode pedal-layout SVGs in `assets/` used by the manual. Never hand-edit the SVGs.
- `gen_icons.py` — generates the knob-direction icons in `assets/` used by the manual.
- `manual.css` — stylesheet for the PDF manual build.
- `updater/` — the web firmware updater application itself (see `WEB_UPDATER.md`).
