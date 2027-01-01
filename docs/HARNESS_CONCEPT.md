# Single Harness Concept — footswitches, presets, scenes

Status: **concept agreed 2026-12-16.** The preset part was tried first on
ChronoTron3. The unified pedal (`UNIFIED_PEDAL_PLAN.md`) now has presets, the
module choice and the NitroTron3 modules; tested on the computer, first hardware
test running. One bypass state for the whole pedal is being built. Scenes are
not built.

One harness for every module, replacing the separate NitroTron3 (banks and
presets) and ChronoTron3 (tap tempo) ones. Goal: simple enough to use on stage
without memorising anything.

## Footswitches

| | Function |
|-|-|
| FS1 | The module's own: tap tempo, or scene on/off if the module has no tempo |
| FS2 | On/off (bypass). One state for the whole pedal: it stays the same when SW3 selects another module (builder, 2027-01-01) |
| FS1 + FS2 short | Opens preset mode |
| FS1 + FS2 held 2 s | Bootloader (only outside preset mode) |

Modules may put a second function on a hold, as they do today.

| FS1 | Modules |
|-|-|
| Tap tempo | Vestige, Mnemonic, Sprawl |
| Scene | Bordun, Schism, Explorer / Armitage |

**No mute on FS1 (builder, 2027-01-01, final).** NitroLab once had one as a test
tool; it was never wanted on the pedal and is removed everywhere. Until scenes
exist, FS1 does nothing in these three modules. Modules without their own
footswitch functions get neither footswitches nor LEDs (`own_feet` in
`pedals/unified/main.cpp`).

## Preset zero: the working sound

- Each mode has one working sound, preset zero: knobs, SW1, SW2, tempo.
- It saves itself: while it plays, every change is kept. It reaches the flash
  after 3 s without a change.
- **The pedal always starts on zero**, in every mode. A preset is a deliberate
  gesture, an alternate point to recall during a set, not a state to boot into:
  nothing on the pedal would show it.
- There is no manual mode. After a mode switch or power-up the stored sound
  plays, not the physical knob positions.
- A knob takes over once it is moved. A toggle takes over once it is flipped.
- A mode that has never been used starts from the physical positions.
- SW3 always selects the mode by its physical position.

## Presets

Two per mode, saved by hand. Loading one leaves zero untouched. Changes on a
loaded preset are temporary: they survive a mode switch, and are gone after
loading anything else or a power cycle, unless saved. Load it again to get the
exact preset back.

In preset mode:

| Gesture | Result |
|-|-|
| FS1 or FS2, released before 1.5 s | Load preset 1 or 2, preset mode ends |
| FS1 or FS2, held 1.5 s | Save to preset 1 or 2 at that moment, preset mode ends |
| FS1 + FS2 | Back to zero, preset mode ends |

- The save acts under the foot and the LED flash says it went through: hold
  until it flashes. Loading and going to zero act on release.
- There is no gap between load and save, so no press goes unanswered (except
  loading an empty preset).
- After a save the pedal is on the preset just saved; zero keeps its own sound.
- On zero, FS1 + FS2 is the way to leave without a change. On a preset, load it
  again. A changed preset has no way out except saving or losing the change.
- **Preset mode never closes by itself.** The player opens it ahead of time and
  fires at the exact moment.
- Loading an empty preset does nothing; preset mode stays open.
- Not stored: recorded loops, frozen audio, on/off.

## LEDs

The foot covers the LEDs, so every confirmation lasts long enough after the
release to be read.

| State | LEDs |
|-|-|
| Preset mode open | Rapid alternating until the player acts |
| Loaded | That side solid for 1 s, other side off |
| Back to zero | Both solid for 1 s |
| Saved | That side blinks fast from the save until 2 s after release, other side off |

The footswitches work normally during a confirmation. All times are starting
values, to be tuned by feel.

## Telling "both" from a single press

Outside preset mode the two presses must land within 60 ms of each other.
Holding FS1 and pressing FS2 later keeps its meaning in the module. The cost:
modules get every press 60 ms late. Tap intervals stay exact.

Inside preset mode any overlap of the two counts as "both", so a sloppy "back to
zero" can never load or save a preset.

## Scenes (FS1 on modules without tempo)

*FS1 on = the same sound, with a few knobs somewhere else.*

- FS1 off: the base sound. FS1 on: its LED is lit.
- A knob turned while FS1 is on gets a second value, for the scene only.
- Knobs not touched in the scene follow the base, so a base tweak carries into
  both.
- Holding FS1 clears the scene: it equals the base again.
- Knobs only. Toggles are shared by both.
- Switching is **instant**. No glide for now: it raises too many questions, such
  as whether pitch slides or steps through its values.
- A preset stores base and scene together and always loads with FS1 off.

Examples: Bordun with a second tuning, Schism with a distortion boost.

## Later

- Built in the unified pedal: three slots, modules chosen in a browser tool and
  read at startup. Only the chosen modules get memory, which is what makes all
  modules fit in one firmware.
