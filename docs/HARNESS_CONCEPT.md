# Single Harness Concept — footswitches, presets, scenes

Status: **concept agreed 2026-12-16.** The preset part is being tried first on
ChronoTron3 (feel test). Scenes, startup slot configuration and the move of the
NitroTron3 modules are not built.

One harness for every module, replacing the separate NitroTron3 (banks and
presets) and ChronoTron3 (tap tempo) ones. Goal: simple enough to use on stage
without memorising anything.

## Footswitches

| | Function |
|-|-|
| FS1 | The module's own: tap tempo, or scene on/off if the module has no tempo |
| FS2 | On/off (bypass) |
| FS1 + FS2 short | Opens preset mode |
| FS1 + FS2 held 2 s | Bootloader (only outside preset mode) |

Modules may put a second function on a hold, as they do today.

| FS1 | Modules |
|-|-|
| Tap tempo | Vestige, Mnemonic, Sprawl |
| Scene | Bordun, Schism, Explorer / Armitage |

## The current sound

- Each mode has one current sound: knobs, SW1, SW2, tempo.
- It survives mode switches and power cycles. Tweaks always stay.
- There is no manual mode and no slot 0. After a mode switch or power-up the
  stored sound plays, not the physical knob positions.
- A knob takes over once it is moved. A toggle takes over once it is flipped.
- A mode that has never been used starts from the physical positions.
- SW3 always selects the mode by its physical position.

## Presets

Two per mode. Loading a preset makes it the current sound; load it again to get
the exact preset back.

In preset mode:

| Gesture | Result |
|-|-|
| FS1 or FS2, under 0.5 s | Load preset 1 or 2, preset mode ends |
| FS1 or FS2, 0.5 to 1.5 s | Nothing, preset mode stays open |
| FS1 or FS2, over 1.5 s | Save to preset 1 or 2, preset mode ends |
| FS1 + FS2 | Leave, nothing changes |

- Everything acts on release.
- The gap between load and save is there because the foot hides the LEDs: a
  save released too early must not turn into a load and lose the sound.
- **Preset mode never closes by itself.** The player opens it ahead of time and
  fires at the exact moment.
- Loading an empty preset does nothing; preset mode stays open.
- Not stored: recorded loops, frozen audio, on/off.

## LEDs

The foot covers the LEDs, so every confirmation starts on release and is long
enough to read.

| State | LEDs |
|-|-|
| Preset mode open | Rapid alternating until the player acts |
| Loaded | That side solid for 1 s, other side off |
| Saved | That side blinks fast for 2 s, other side off |

The footswitches work normally during a confirmation. All times are starting
values, to be tuned by feel.

## Telling "both" from a single press

Outside preset mode the two presses must land within 60 ms of each other.
Holding FS1 and pressing FS2 later keeps its meaning in the module. The cost:
modules get every press 60 ms late. Tap intervals stay exact.

Inside preset mode any overlap of the two counts as "both", so a sloppy "leave"
can never load a preset.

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

- Three slots, modules chosen at startup through a browser tool. Only the chosen
  modules get memory, which is what makes all modules fit in one firmware.
