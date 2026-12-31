# Unified pedal + editor — plan

Status: **go for slices 1 and 2 (2026-12-31). Slice 1 built and checked on
the host, not yet run on the pedal.** Builds on `HARNESS_CONCEPT.md`
(footswitches, presets, LEDs) and `ARCHITECTURE.md` (Module interface).

**Goal:** one firmware with all six modules. The player picks which module sits
on each SW3 position in a browser app, which also explains the modules, updates
the firmware and backs up presets.

## Decided

- Armitage = NitroLab's Explorer, SW3 MIDDLE instance.
- Schism SW1 MIDDLE = PLL. Sprawl = the ChronoTron3 version.
- FS1 on Bordun and Schism: unused in the first version.
- The app may restart the pedal into update mode; the footswitch hold stays.

## 1. Feasibility

Measured from builds of `b96f8d7` (chronotron3, nitrotron3m bass + explorer).

| Resource | Need | Limit | Verdict |
|-|-|-|-|
| Program (SRAM) | under 409 KB: both firmwares added up, shared code counted twice (223,620 + 184,824 bytes) | 491 KB | fits; the guitar copies of Bordun / Schism come on top, their size is not measured |
| Audio buffers (SDRAM) | ~26 MB for all modules | 67 MB | fits, no loading needed |
| RAM_D2 | ~36 KB (Vestige + Armitage) | 262 KB | fits |
| Fast memory (DTCM), all six modules | ~149 KB | 131 KB | **does not fit** |
| Fast memory, worst three (Vestige + Armitage + Sprawl) | ~119 KB | 131 KB | fits, ~12 KB left for the stack: **tight** |

Module state in fast memory: Vestige 43.6 KB, Armitage (explorer) 25.5 + 4.1,
Sprawl 16.1, Mnemonic 12.9, Schism 12.2, Bordun 0.3; shared envelope + tracker
4.2; system ~29.

**As built (slice 1, `pedals/unified/`):** program 333 KB = 68 %, including the
guitar copies of Bordun and Schism. Fast memory leaves **7.9 KB** for the stack,
less than estimated above: the arena is sized for Vestige + Armitage + Schism +
shared tracker (86 KB), and three modules each keep a 2 KB grain window table.
Largest single stack frames ~1.4 KB (main loop) and ~1.1 KB (audio), so it should
hold. **Fixed 2026-12-31:** `pedals/unified/unified.lds` moves 17 KB of libDaisy
driver state (USB buffers, UART / SPI handles) to normal memory: **26 KB** free
for the stack (ChronoTron3 today: 29 KB), program 349 KB = 71 %.

No pedal is at hand for now, so confidence comes from the host:
`tools/host/run.sh` (audio bit-exact) and `tools/emu/compare.py` (the real ARM
code of both firmwares in an emulator: instruction counts, stack, audio).

**Result (2026-12-31): go on without the pedal.** Vestige, Mnemonic and Sprawl
against ChronoTron3, 14 scenarios with sound: identical audio, instruction count
-0.4 % .. +0.0 % (heaviest: Vestige degrade, peak 289,000 per 1 ms block in both).
Deepest stack in one call 2.1 KB of 26 KB. Bordun, Schism and Armitage: their
audio functions are the same machine code as in nitrotron3m (disassembly
compared). **Still open, needs the pedal before a release:** memory timing
(caches, SDRAM waits, interrupts are not in the emulator) and USB.

Consequences:

- **Only the chosen modules are created, at start.** All code is present; each
  chosen module gets its state in fast memory, as today. A change needs a
  restart, not a reflash.
- **If 12 KB of stack is too little:** move system buffers (serial, SPI: ~8 KB)
  or Sprawl's state out of fast memory. Slice 1 measures this.
- **One engine per module.** The same module on two slots shares its engine:
  three Vestiges would need 131 KB of fast memory alone. Each slot has its own
  sound and presets; loops, tails and freezes carry across the switch.
- **CPU:** only the active module runs, as today. But code moves in memory,
  which can change speed. Slice 1 compares each module with its current build.

Code hazard: modules read identically named constants with different values
(`TRACK_*`, `PHASER_*`), and shared blocks compile against them. Linked
together, the linker would silently keep one version. Each module, and each
bass / guitar variant, therefore gets its own namespace. Bass / guitar changes
array sizes, so Bordun and Schism are compiled twice and chosen at start.

### Browser

| | Chrome / Edge / Opera desktop | Firefox desktop 151+ | Safari, iPhone |
|-|-|-|-|
| Explore the modules | yes | yes | yes |
| Configure, presets (Web Serial) | yes | yes, asks for a permission add-on | no |
| Firmware update (WebUSB) | yes | no | no |

Recent Chrome on Android may work on some phones; not a target.

The pedal shows up as a different USB device in update mode, so the browser asks
for permission a second time on the first update.

## 2. Modules

| Module | Source | FS1 | Bass / guitar |
|-|-|-|-|
| Bordun | nitrotron3m | free | yes |
| Sprawl | chronotron3 (tap tempo, freeze, trail bypass) | tap / freeze | one tuning |
| Schism | nitrotron3m (SW1 MID = PLL) | free | yes |
| Armitage | nitrolab `explorer` (SW3 MID instance) | wet mute | one tuning |
| Mnemonic | chronotron3 | tap / hold gesture | one tuning |
| Vestige | chronotron3 | tap | one tuning |

- FS2 = bypass everywhere. Bordun, Schism and Armitage get it from the shell.
- FS1 on Bordun and Schism does nothing in the first version. Scenes
  (`HARNESS_CONCEPT.md`) come later as one harness feature, not per module.
- No tuning changes. Every module must render bit-identically to its source
  build on the host.

## 3. Stored on the pedal

- **Setup:** module per slot, bass / guitar, input sensitivity (later).
- **Sounds:** zero + 2 presets per module copy, e.g. Sprawl #1 and Sprawl #2.
  They belong to the module copy, not the SW3 position: moving a module takes its
  presets along, removing it keeps them for its return.
- Each sound records its module's **control revision**. When an update changes
  what a knob does, the editor marks older presets instead of hiding it.
- New flash area, two alternating copies. ChronoTron3 presets are migrated.
  NitroTron3's 24 presets are not (different model); their area is left alone.
- An invalid setup falls back to Bordun / Sprawl / Schism.

## 4. Pedal <-> app

- USB serial in the normal firmware: identify, read / write setup, read / write
  sounds, live control positions, restart, restart into update mode.
- Handled in the main loop, never in the audio interrupt.
- This changes a decision in `DEV_INTERFACE.md`: release builds get a USB way
  into update mode. The footswitch gesture stays as the fallback.
- Settings are few and curated, with safe ranges. The hundreds of development
  constants stay in devtool.

## 5. The app

One page, no account, no server. Works without a pedal as a showcase.

**One workspace** (builder, 2026-12-31; replaces separate Pedal / Modules /
Presets pages):

| Part | Content |
|-|-|
| Top | The three SW3 positions in their module colours, "Change module" opens the picker with all six; bass / guitar; Revert and Write to pedal appear only when something changed |
| Left | The pedal, always visible; every knob, switch and footswitch can be operated |
| Right | Short description, the sounds stored on the pedal (current, preset 1, preset 2) to look at, and the one control being touched: scale, its value in musical units, what each side does |
| Firmware | Second page: update (backup first), save and restore a backup file |

Turning a control in the app only shows what it does; stored sounds are never
changed from here (builder: no preset copying / editing unasked).

Every control shows **what will be heard** (A2, 480 Hz, 4 repeats, echo 550 ms),
never a clock position. The formulas are the modules' own; the real app must
take them from one shared description and test them against the module code.

**Look, from nitromahalia.net:** white sheet on black, the band's own lettering
for the name, Arial, red = clickable, red block = action, red picture frame =
selected, choices written as BASS / GUITAR. Not taken over: running text in
capitals, the yellow edge on small text, dotted lines. No greys, icons or boxes
in the app itself.

- **One description file per module** (controls, labels per switch position,
  texts, colours, control revision) feeds the app, the manual drawings and the
  README tables. Today these are three separate sources.
- **Look:** the ink drawing of the pedal (black, white, red offset hatching) and
  nitromahalia.net (red, yellow misprint edge, dotted rules, caps). The existing
  JPG is a flat image in perspective, so the pedal is redrawn as SVG with
  separate knobs, switches, LEDs and label fields.
- **Direction (builder, 2026-12-31): poster print, more punk than arty**,
  plain paper labels, photocopy dirt. The band carries the module name.
  Around each knob the manual's icon language: arrow = one direction, noon tick +
  two arrows = bipolar, separate ticks = steps; the active side is inverted.
  Vestige's Time knob has its own: blocks at both ends = free loop length.
  Mockup: `docs/mockups/editor.html`.
- **Colour pairs, no pastels and no all-primary set:** Bordun black / yellow, Sprawl grey /
  cyan, Schism white / red, Armitage blue / white, Mnemonic bottle green /
  acid green, Vestige strong pink / black.
  A module always shows its colours, also when it is not selected (outline =
  selected).
- **Modules are chosen in a picker** with an overview of all six, not a drop-down.
- **Wording = the user manual's style:** what a control does, range, noon. No
  slogans, no invented sound names. Texts are written from the module code, not
  from comments or older docs (several were outdated).
- **Per module:** its colour pair and one icon in the same hand.
- Built with TypeScript + Svelte, published by the existing Pages workflow.
  Replaces `docs/updater/`; its flashing code is reused.

## 6. Slices

Each slice ends in something to try. **R** = builder review before going on.

1. **Fit proof.** All six modules in one firmware (`pedals/unified/`), trio
   fixed in code, three modules created at start. Host: bit-identical per
   module. Pedal: stack and CPU for the heaviest trio. **R: listen.**
   *If it fails:* prebuilt firmware per module combination, and a change of
   modules becomes a reflash from the same app.
2. **Look.** Pedal drawing, colours + icons for six modules, the four views as
   clickable mockup. Independent of slice 1. **R: direction, then details.**
3. **Harness.** Setup storage, presets per module copy, bass / guitar at start,
   FS2 bypass for all, migration. **R: play it.**
4. **Showcase app.** The workspace without a pedal, six description
   files. **R: texts and labels.**
5. **Connect.** USB link; configure, restart, live control positions on the
   drawing. **R: whole flow.**
6. **Update.** Flashing in the app, versions, backup first.
7. **Presets.** Inspect, backup, restore, copy.
8. **Beta.** Release, manual from the description files, retire the old
   updater, clean up docs and superseded pedal targets (list first, delete only
   after a go).
9. **After the beta.** Scenes on FS1, input sensitivity, other instrument
   settings.

The shipping `pedals/nitrotron3/` stays untouched until slice 8.

## 7. Risks

| Risk | Handling |
|-|-|
| Stack too small with the heaviest trio | measured first (slice 1); ways out in section 1 |
| Vestige is close to the CPU limit; new memory layout | compare against the current build on the pedal |
| Modules still change during the beta | control revision per module; descriptions live next to the code |
| Update fails halfway | bootloader stays intact, retry from the app |
| Agents cannot reach the pedal through the app's own browser (no device picker) | simulated pedal for development; real USB is tested by the builder in Chrome |
