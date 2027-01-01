# Unified pedal + editor — plan

Status: **slices 1 and 3 to 7 built and tested on the computer; first hardware
test running (2027-01-01).** Builds on `HARNESS_CONCEPT.md`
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
| Armitage | nitrolab `explorer` (SW3 MID instance) | - | one tuning |
| Mnemonic | chronotron3 | tap / hold gesture | one tuning |
| Vestige | chronotron3 | tap | one tuning |

- FS2 = bypass everywhere. Bordun, Schism and Armitage get it from the shell.
  One state for the whole pedal: the shell passes it to the module on a slot
  change (`Module::SetBypass`). The pedal starts on, so Vestige does too. Vestige
  entered in bypass fades its loops out and deletes them, unless they are kept.
- FS1 on Bordun and Schism does nothing in the first version. Scenes
  (`HARNESS_CONCEPT.md`) come later as one harness feature, not per module.
- No tuning changes. Every module must render bit-identically to its source
  build on the host.

## 3. Stored on the pedal

- **Setup:** module per slot, bass / guitar, input sensitivity.
- **Sounds:** zero + 2 presets per module copy, e.g. Sprawl #1 and Sprawl #2.
  They belong to the module copy, not the SW3 position: moving a module takes its
  presets along, removing it keeps them for its return. Each position stores which
  copy it holds, so a second Sprawl above the first does not take over its presets
  (`AssignCopies` in `harness.h`).
- Each sound records its module's **control revision**. When an update changes
  what a knob does, the editor marks older presets instead of hiding it.
- New flash area, two alternating copies. ChronoTron3 presets are migrated.
  NitroTron3's 24 presets are not (different model); their area is left alone.
- An invalid setup falls back to Bordun / Sprawl / Schism.

## 4. Pedal <-> app

- USB serial in the normal firmware: identify, read / write setup and sounds,
  **live control values in both directions**, load / save presets, restart,
  restart into update mode.
- Live values go where a loaded preset's values already are (`PresetLayer`: the
  modules read stored values, a physical knob takes over when moved). So slice 3
  gives that layer an input for values from outside. Open until tried on a pedal:
  how smooth it feels (values are read every 10 ms) and USB noise.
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
| Top | Pages, connection state, Restart pedal |
| Module switch | The three modules stacked like the switch positions, a drawn switch beside them shows which one is on (builder: no "SW3 UP" labels); "Change" opens the picker with all six modules |
| Left | The pedal, always visible; every knob and switch can be operated. First click selects and explains, dragging a knob or a click on a switch changes it. With a finger, every tap on a switch flips it at once (builder, 2027-01-01) |
| Below the pedal | Current / preset 1 / preset 2 with Save, and the example sounds |
| Right | One line per control. The control being touched opens with its full explanation (phone: panel at the bottom) |
| Settings | Second page: bass / guitar, input sensitivity |
| Firmware and backup | Third page: update (backup first), save and restore a backup file |

**The app is a remote control (builder, 2026-12-31).** Nothing is collected and
transferred later: no write button, undo or discard.

- Turning a control in the app is heard on the pedal at once; turning it on the
  pedal moves it in the app. The last one touched counts.
- Same rules as the footswitches: "current" saves itself, changes to a loaded
  preset are temporary, Save stores to preset 1 / 2 (asks before overwriting).
- **Nothing ever restarts the pedal by itself (builder).** A module or bass /
  guitar choice waits in the app; the app marks it "after restart" and the
  pedal keeps playing what is loaded until the player presses Restart pedal
  (always in the same place, yellow while something waits).
  The "still running the old one" lines are yellow on black with a warning sign. Choosing the old one again
  clears it. The firmware must not restart on a setup change either.
- **The pedal counts, not the app (builder, 2027-01-01).** A choice that needs a
  restart is sent together with Restart pedal, not before. Undo changes, or connecting
  again, goes back to what the pedal runs. Connecting shows only what is on this
  pedal, nothing of another one. (Before, the choice was stored at once.)
- **Below the pedal (builder, 2027-01-01):** one line per action, each with its name: Play
  (Preset 0, 1, 2), Save as, Examples. Loading and saving never share a
  button. Preset 0 = the working sound (preset zero);
  this is its only name for players.
- **Undo (builder, 2027-01-01):** one step at a time, button next to the presets and
  Cmd / Ctrl + Z: knob, switch, loaded sound, overwritten preset, chosen module. Only
  what was done in the editor, since the last connection. Not: what was done on the
  pedal, a preset saved into an empty place (the firmware cannot empty one). No redo.
- **Android:** connecting works over WebUSB (`app/src/lib/transport.ts`), tested by the
  builder on a Pixel 6a (2027-01-01). Updating from a phone is not tested. No iPhone.
- Without a pedal everything can be explored; connecting shows what the pedal has.
- **Anything in several steps is guided (builder, 2027-01-01):** numbered steps, all
  visible from the start, one thing to do per step, a clear end. Written for players
  who know little about computers. No screen appears that the player does not need,
  and no text that says what is expected anyway. Example: `app/src/ui/Update.svelte`.

**Input sensitivity:** one value for all modules plus one per module, in dB,
0 = today's tuning (must stay bit-identical). It shifts detection only, never the
volume: Bordun / Schism envelope, Sprawl attack detection (`TRANSIENT_GATE`),
Schism / Mnemonic PLL input (`*_PLL_GATE_THR`), Schism random steps
(`PHASER_SH_ATTACK_*`), Armitage note detection (`EXP_ONSET_FLOOR`), Vestige
recording start (`VESTIGE_AUTO_THRESH`). Each module multiplies these constants by the
factor from `Module::SetDetect()`. Range -12 to +12 dB each.

Every control shows **its own setting** in musical units (A, octave 3, 480 Hz,
4 repeats, echo 550 ms): never a clock position, never a result that combines
several knobs. The formulas are the modules' own; the real app must
take them from one shared description and test them against the module code.
Vestige's Time knob has its own scale: in time between the end stops, free loop
length at either end stop.

Two typefaces only: Impact for names, Arial for everything else. No dotted lines.

- **One description file per module** (controls, labels per switch position,
  texts, colours, control revision) feeds the app, the manual drawings and the
  README tables. Today these are three separate sources.
- **Look:** the ink drawing of the pedal (black, white, red offset hatching) and
  nitromahalia.net (red, yellow misprint edge, dotted rules, caps). The existing
  JPG is a flat image in perspective, so the pedal is redrawn as SVG with
  separate knobs, switches, LEDs and label fields.
- **Direction (builder, 2026-12-31): poster print, more punk than arty**, torn
  paper labels, photocopy dirt. The band carries the module name.
  Around each knob the manual's icon language: arrow = one direction, noon tick +
  two arrows = bipolar, separate ticks = steps; the active side is inverted.
  Mockup: `docs/mockups/editor.html`.
- **Colour pairs, no pastels and no all-primary set:** Bordun black / yellow, Sprawl grey /
  cyan, Schism white / red, Armitage blue / white, Mnemonic bottle green /
  acid green, Vestige strong pink / black.
  Wherever a module appears (switch, picker) it looks like the pedal: body colour
  with dirt, torn band with icon and name in the band's own colours, text on paper
  (builder: two flat colours are dull). `app/src/ui/ModuleBand.svelte`.
  A module always shows its colours, also when it is not selected (outline =
  selected). The app itself stays black on white, without a dark page background (builder, 2027-01-01).
- **Modules are chosen in a picker** with an overview of all six, not a drop-down.
- **Wording = the user manual's style:** what a control does, range, noon. No
  slogans, no describing what the app does by itself ("saves itself"). Say what
  to do or what it is. (Example sounds do have names, see below.) Texts are written from the module code, not
  from comments or older docs (several were outdated).
- **Example sounds (builder, 2026-12-31: must not get lost):** named ready-made
  sounds per module to choose from, 18 drafts in `docs/EXAMPLE_SOUNDS.md`. To be
  tuned by ear before release.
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
   FS2 bypass for all, migration, input for live values, input sensitivity.
   **R: play it.**
   Built 2026-12-31 (`pedals/unified/harness.h`), tested on the computer only
   (`tools/host/test_unified_harness.cpp`); not yet run on a pedal. Setup and
   sensitivity can be changed only through the live input until slice 5;
   `make PEDAL=unified SLOTS=... INSTRUMENT=...` forces them for a build.
4. **Showcase app.** The workspace without a pedal, six description
   files, example sounds. **R: texts and labels.**
   Built 2026-12-31: `app/` (`task editor`). It replaces the mockup. Values are tested against the real
   module code (`tools/app-facts.sh`).
5. **Connect.** USB link; configure, live editing in both directions. **R: whole flow.**
   Built 2026-12-31, not yet run on a pedal: `pedals/unified/link.h` (protocol) and
   `app/src/lib/link.ts`. The virtual pedal = the real firmware running on the
   computer (`tools/virtual-pedal.sh`, `?pedal=virtual`) stands in for the
   hardware, also in the tests. Settings page: input meter against the detection
   threshold of the playing module (`Module::DetectLevel`).
6. **Update.** Flashing in the app, versions, backup first.
   Built 2026-12-31, tested against a simulated bootloader only:
   `app/src/lib/firmware.ts`. `tools/editor-firmware.sh` puts a version into the
   editor; none is in it yet, so only "Install from file" works.
7. **Backup.** Save and restore one file (built 2026-12-31, `app/src/lib/backup.ts`).
   No copying between presets (builder: nobody asked for it).
8. **Beta.** Release, manual from the description files (written 2027-01-01,
   `docs/manual/`, `make manual-v1`; it always follows the editor), retire the old
   updater, clean up docs and superseded pedal targets (list first, delete only
   after a go).
9. **After the beta.** Scenes on FS1. Hearing the modules in the browser without
   a pedal (the DSP already builds for the computer; WebAssembly not tried).

The shipping `pedals/nitrotron3/` stays untouched until slice 8.

### First test on the pedal

Everything above ran on the computer only. In this order, 1 first because it
decides whether the rest makes sense:

1. `task flash-unified-a`, then `task flash-unified-b`, each with `task log`:
   every module on SW3, `cpu_max` below 1000 and `stack_free` well above 0.
   Sound as before?
   **A done 2027-01-01** (`84898f5`, builder: "looks good"), peaks of 1000:
   Vestige 554, Sprawl 497, Armitage 328; `stack_free` 14052 of 19792. Not known
   whether Vestige was at its heaviest (two loops + rhythm).
   **B run 2027-01-01** (`f9a3f62`): Mnemonic 548, Schism 538, Bordun 437;
   `stack_free` 14188 of 19792. Builder's verdict on sound and shared bypass
   still open. Start-up of the modules: A 1946 ms, B 61 ms.
2. `task flash-unified`: starts with Bordun / Sprawl / Schism, footswitch presets,
   sounds still there after switching off. ChronoTron3's presets taken over?
3. Listen while a sound is saved (3 s after the last change): any click or gap?
4. Editor in Chrome (`task editor`, then http://127.0.0.1:8791/ without
   `?pedal=virtual`), Connect. Turn knobs on both sides while playing: smooth?
   USB noise with the cable in?
5. Change a module, Restart pedal: comes back by itself?
6. Settings: meter and sensitivity with real playing, first Vestige.
7. Firmware and backup: save a backup, "Install from file" with
   `build/NitroTron3.bin`, presets still there afterwards?
8. Example sounds: tune by ear, positions into `examples` in `app/src/modules/*.ts`.

## 7. Risks

| Risk | Handling |
|-|-|
| Stack too small with the heaviest trio | measured first (slice 1); ways out in section 1 |
| Vestige is close to the CPU limit; new memory layout | compare against the current build on the pedal |
| Modules still change during the beta | control revision per module; descriptions live next to the code |
| Update fails halfway | bootloader stays intact, retry from the app |
| Agents cannot reach the pedal through the app's own browser (no device picker) | simulated pedal for development; real USB is tested by the builder in Chrome |
