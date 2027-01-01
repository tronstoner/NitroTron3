# Architecture — multi-pedal platform (proposal)

> **Status: platform refactor done; module architecture explored next in
> ChronoTron3.** The shared `core/` library + `pedals/nitrotron3/` + the `PEDAL=`
> selector (migration steps 1–4 below) are built and byte-identical to v0.5.1 —
> this is the stable point the branch merges to `main`. The Module interface is
> then validated by building the **ChronoTron3** bundle; **NitroTron3 is left
> untouched** to avoid regression risk (its module carve is deferred).
>
> **Current work:** the unified pedal (`pedals/unified/`), one firmware with all
> six modules; the player chooses them in the editor. See `UNIFIED_PEDAL_PLAN.md`.

## Why restructure

The repo has produced a lot of reusable groundwork (DSP building blocks,
hardware bring-up, control handling, a preset system). We want to build new
pedals on top of it without (a) starting from scratch, (b) forking the whole
firmware per idea, or (c) being forced into NitroTron3's preset/footswitch
scheme when a new pedal wants its footswitches for something else.

Before this refactor two files carried everything and fused concerns that want
to be separate (paths below are the pre-refactor locations; where each moved is
noted):

- **`NitroTron3.cpp`** (now `pedals/nitrotron3/main.cpp`) — the pedal wiring
  (audio dispatch, mode routing) **plus** reusable knob/scalar helpers trapped
  inside it (`Mapf`, `MapCutoff`, `Quantize`, `MixCurve`, …), since lifted to
  `core/util/knob_map.h`.
- **`preset_system.h`** (now under `pedals/nitrotron3/`) — reads the Hothouse
  hardware (footswitches, toggles, knobs, debounce/edge/hold) **and** decides
  what it all *does* (banks, flash recall, LED policy, SW3 = mode, bootloader
  gesture). The read half now also exists as `core/io/control_surface.h` for the
  new pedals; this file was left intact.
- **DSP blocks** — already clean, swappable building blocks (`env_follower`,
  `moog_ladder`, `phaser`, `grain_voice`, `poly_octave`, `clouds/…`), now
  relocated to `core/blocks/`.

The fix is to introduce two **seams**: one between the reusable *platform* and a
specific *pedal*, and one between a *pedal* and the self-contained *modes* it
hosts.

## Terminology

Precise words, because we now have several kinds of "unit":

- **block** — a fine-grained DSP building block, header-only (`env_follower`,
  `moog_ladder`, `phaser`, `grain_voice`, `poly_octave`, `clouds`). The
  ingredients. (These are what earlier drafts loosely called "modules".)
- **module** — a self-contained, **swappable** unit that owns its control
  mapping, its footswitch behavior, *and* its DSP graph (composed from blocks).
  This is the real unit of reuse and the thing a build can include or leave out.
- **mode** — the user-facing term for a selectable module slot ("SW3 selects
  the mode"). A mode is *implemented by* a module. Manuals keep saying "mode".
- **shell** — the per-pedal frame: hardware bring-up, the control surface, mode
  selection (**SW3, uniform across every pedal**), bypass, the reserved
  bootloader gesture, and the list of modules the build composes.

## The layers

```
┌─ core/  (platform — every pedal reuses it) ──────────┐
│   blocks/   DSP building blocks (header-only)        │
│   io/       control_surface: hw read + debounce/     │
│             edge/hold, LED helpers   (no policy)     │
│   util/     knob mapping + math helpers              │
└──────────────────────────────────────────────────────┘
             ▲                        ▲
             │ composes               │ composes
┌─ pedals/<pedal>/  (one firmware target) ─────────────┐
│   shell        mode select · bypass · reserved       │
│   (main.cpp)   both-FS bootloader gesture            │
│   modules/     one per mode — each owns its          │
│                controls + footswitches + DSP         │
│   constants.h  build-time config / feature flags     │
└──────────────────────────────────────────────────────┘
```

- **core/** is the platform. It is pedal-agnostic, has no opinion about what a
  footswitch means, and never touches flash.
- **pedals/`<pedal>`/** is one pedal = one firmware target. It composes a set of
  modules and provides the shell around them.
- **A module** is the swappable unit. Because it carries its own footswitch
  behavior, two modules in the same pedal can use the footswitches completely
  differently, and a module can (eventually) move between pedals unchanged.

## Target directory layout

```
src/
  core/
    blocks/     env_follower.h moog_ladder*.h phaser.h grain_voice.h
                poly_octave.h synth_osc_*.h freq_shifter.h bitcrush.h
                grendel.h resampler.h ring_buffer.h peak_limiter.h clouds/ …
    io/         control_surface.h   # Hothouse read, debounce, edge/hold, LEDs
    util/       knob_map.h math.h    # Mapf, MapCutoff, RemapKnob, Quantize, …
  pedals/
    nitrotron3/
      main.cpp            # shell: init, mode routing, audio dispatch
      preset_system.h     # pedal-level footswitch policy (banks/flash/LEDs)
      modules/
        bordun.h  sprawl.h  schism.h
      constants.h         # config + INSTRUMENT profile
    nitrotron3m/          # prototype: NitroTron3 on the Module system (step 6)
      main.cpp  preset_controls.h  nt3_shared.h  module.h  constants.h
      modules/
        bordun.h  sprawl.h  schism.h        # slot B: Sprawl or ../nitrolab Armitage
    <new_pedal>/
      main.cpp
      modules/
        <mode_1>.h        # owns its own footswitches
        <mode_2>.h        # owns its own footswitches (differently)
        <mode_3>.h        # in discovery — placeholder slot
      constants.h
```

Modules start life under their pedal. When one is genuinely reused by a second
pedal, promote it to a shared `src/modules/` — the Module interface below is
what makes that promotion a *move*, not a rewrite. `src/clouds/` relocates to
`core/blocks/clouds/` unchanged (vendored, keep its LICENSE alongside).

## Seam 1 — control surface (core/io)

Reusable, **no policy**. Wraps the Hothouse and exposes debounced/smoothed
inputs plus footswitch *events*:

```cpp
struct FootswitchEvent {   // per footswitch, refreshed each Tick
  bool     down;           // currently pressed
  bool     rising, falling;// edges this tick
  uint32_t held_ms;        // 0 when up; dwell while held
};

class ControlSurface {
 public:
  void  Init(Hothouse& hw);
  void  Tick(uint32_t tick_ms);         // poll + debounce; from the main loop
  float Knob(int i) const;              // 0..1, smoothed
  int   Switch(int sw) const;           // 0/1/2 toggle position
  const FootswitchEvent& Foot(int fs) const;
  bool  BothHeld(uint32_t ms) const;    // for the reserved bootloader gesture
};
```

## Seam 2 — the Module interface (the swappable unit)

A module is self-contained: it reads controls (including footswitch events),
runs its DSP, and drives whatever LED behavior it wants while active.

```cpp
class Module {                          // one per mode
 public:
  void Init(float sample_rate);
  void Activate();                      // entered this mode
  void Deactivate();                    // left this mode
  void Controls(const ControlSurface& cs, LedView& leds);  // owns FS policy
  void Process(const float* in, float* out, size_t n);
};
```

The shell holds the pedal's modules and routes to the active one. Footswitch
events flow like this:

```
footswitch activity
      │
      ▼
[shell]  both-FS held ≥ 2 s ? ──yes──▶ enter bootloader   (always reserved)
      │ no
      ▼
pedal-level policy installed?  ──yes (NitroTron3: presets)──▶ consumed here
      │ no
      ▼
active module .Controls(...)   ──▶ per-mode footswitch behavior
```

- **NitroTron3** installs a **pedal-level policy** (`preset_system.h`) that
  claims the footswitches across *all* its modes: FS1 cycles presets, banks,
  flash recall, Roman-numeral LEDs, SW3 = mode. Its three modules only supply
  controls + DSP; they don't touch the footswitches. Behavior stays identical.
- **The new pedal** installs **no** pedal-level policy, so each module handles
  the footswitches itself — different from mode to mode, exactly as intended.

The only globally reserved gesture is the both-FS ≥ 2 s bootloader entry; the
shell watches for it in parallel and preempts.

> **Interaction constraint.** Because that gesture is always reserved, a module
> that uses *both* footswitches (or long holds) must coexist with it — hold
> actions under the 2 s threshold are safe; a both-FS hold that runs to 2 s will
> be captured by the shell as bootloader entry. Keep module footswitch actions
> clear of that.

## Composition & build

"Swappable modules / different builds with different modules" = **compile-time
composition**, the pattern already in use (`INSTRUMENT=guitar`,
`MODE_C_POG_ENABLE`). No runtime plugin system needed.

- **`PEDAL=` selector** in the Makefile picks which `pedals/<pedal>/main.cpp`
  builds — exactly mirroring today's `INSTRUMENT=`. One target per pedal.
  `INSTRUMENT` stays orthogonal (a pedal may or may not honor it).

  ```
  make PEDAL=nitrotron3                    # default
  make PEDAL=nitrotron3 INSTRUMENT=guitar
  make PEDAL=<new_pedal>
  ```

- **Which modules a build includes** is a pedal's `main.cpp` composition (+
  `constants.h` feature flags in the `MODE_C_POG_ENABLE` style). Dropping or
  swapping a mode is a local change to one pedal.
- **Module swap** is safe because a module is a leaf that depends only on
  `core/` — never on another module.

## Migration path — status

The completed refactor stages (1–4) kept NitroTron3 firmware **byte-identical** —
both variants (bass `f000e225…`, guitar `5d56b77d…`), gated on a `.bin` checksum
against the v0.5.1 release. Nothing was a big-bang rewrite.

1. ✅ **Relocate DSP blocks** into `src/core/blocks/` (+ `clouds/`). Pure move;
   one added `-I` path, no `#include` lines changed (bare includes resolve via
   `-I` + the compiler's current-file-dir rule).
2. ✅ **Extract `src/core/util/knob_map.h`** — the six pedal-agnostic helpers
   (`Mapf`, `MapCutoff`, `MixCurve`, `Quantize`, `MidiToFreq`, `RemapKnob`).
   Waveshapers (`Wavefold`, `Chebyshev`, …) depend on pedal constants, so they
   stayed with the pedal.
3. ✅ **Add `src/core/io/control_surface.h`** — reusable Hothouse read layer
   (live knob/switch reads + footswitch edge/hold + `BothHeld`).
   **Deviation from the original plan:** added as a *new* file for the new
   pedals to build on; `preset_system.h` was left **untouched** rather than
   retrofitted to consume it. Retrofitting is the highest byte-identical hazard
   (a combo-timer entanglement — see the extraction dossier) for zero functional
   gain, so it is deferred as optional cleanup. Verified by temp-including the
   header (both variants stayed byte-identical → zero codegen).
4. ✅ **Move NitroTron3 into `pedals/nitrotron3/`** (`main.cpp`, `constants.h`,
   `preset_system.h`) + `PEDAL=` selector (default `nitrotron3`); the rebuild
   stamp now tracks `PEDAL`+`INSTRUMENT`. The file kept the name
   `preset_system.h` (renaming the file without the `PresetSystem` class it
   holds buys nothing).
5. ⬜ **Build ChronoTron3 as the module-architecture proving ground.** Scaffold
   `pedals/chronotron3/` and implement its modules (`vestige`, `mnemonic`,
   `armitage`) against the Module interface — designed clean here rather than
   retrofitted. This is where the interface actually gets validated, and it is
   the next work *after* this branch merges.
6. 🧪 **Prototyped as `pedals/nitrotron3m/` (2026-10-24, `a26d948`).** The shipping
   `pedals/nitrotron3/` is untouched (byte-identical, bass + guitar). nitrotron3m =
   Bordun / Sprawl / Schism carved **verbatim** from `pedals/nitrotron3/main.cpp`
   into `modules/{bordun,sprawl,schism}.h` (all `OwnsOutput()`, own K6 law);
   the unchanged `PresetSystem` (included from `../nitrotron3/preset_system.h`)
   keeps footswitches, LEDs, flash, bypass and the DFU gesture, and feeds the
   modules through `preset_controls.h` — a `ControlSurface` stand-in with the same
   API backed by the preset edit buffer (footswitch events idle, so modules never
   see FS; their LED writes go to sink LEDs). Shared `EnvFollower` + `PitchTracker`
   live in `nt3_shared.h` (attached before `Init`). Slot B is Sprawl or NitroLab's
   Armitage by `NT3M_SLOT_B=sprawl|armitage` (part of the build profile); presets
   share the shipping layout (StorageData v3, QSPI offset 0). 480 MHz boost +
   flush-to-zero; DIAG builds print a CPU heartbeat. Gate: `tools/host/nt3m_ab.cpp`
   renders shipping vs nitrotron3m bit-exact (all three modes, SW3 switching,
   bypass, presets). Hardware test pending. Original note on the deferred step:

   **(Deferred, optional) Carve NitroTron3 into modules.** Retrofitting
   BORDUN / SPRAWL / SCHISM onto the Module interface is **not byte-identical**
   (it changes storage layout + dispatch), and NitroTron3 already ships — so it
   carries regression risk for no user-facing gain today. Leave it alone; do it
   later only if/when true modular builds (OmniTron3) actually pay off, and
   verify by flash-test, not checksum.

Steps 1–4 are done (byte-identical, checksum-gated) and are the **stable
touchpoint** this branch merges to `main`. Step 5 (ChronoTron3) is the next
work; step 6 is deferred.

## Decided

- **SW3 selects the mode on every pedal.** Mode selection lives in the shell and
  is uniform across the family; only what the *footswitches* do varies (per
  module, or per pedal-level policy). This keeps the shell/module boundary
  fixed: the shell owns SW3, the active module owns the footswitches.

- **Curated bundles, not dynamic builds (for now).** A "pedal" is a *curated
  bundle* of modules that compiles to one firmware via `PEDAL=`. We ship a fixed
  set of bundles; there is no dynamic/custom build service yet (that needs a
  server or GitHub CI — deferred, and out of scope while we focus on the
  effects). **Superseded for the unified pedal:** the player chooses the modules
  in the editor (`UNIFIED_PEDAL_PLAN.md`). The repo is named NitroTron3 for historical reasons; conceptually
  the repo is the *platform* and each bundle is one product built from it.
  Planned bundles:
  - **NitroTron3** — the original bundle (BORDUN / SPRAWL / SCHISM).
  - **ChronoTron3** — `vestige` (looper/freeze) · `mnemonic` (tap-tempo delay) ·
    `armitage` (impulse synth / resonator / drone). SW3 A/B/C = vestige /
    mnemonic / armitage (working titles; order provisional). Specs live in
    `docs/ChronoTron3/`.
  - **OmniTron3** — the future *custom-build* offering (user-selected module
    sets), once dynamic builds exist. Not scoped now.

## Open questions

- **Third mode still in discovery** — its module slot is a placeholder; the
  interface should not be locked purely around the two defined modes.
- **When to promote a module to shared `src/modules/`** — proposal: only on the
  first genuine second use, to avoid premature generality.
- **Cross-pedal platform constants** — sample rate, block size, peak limiter,
  DFU address: platform defaults in `core/`, per-pedal `constants.h` may
  override.
- **Docs & skills** — path references (`tune`/`update-controls`/`release` skills,
  `AGENTS.md`, `agents-instructions.md`, mode docs) were repointed to
  `pedals/nitrotron3/` after step 4. A fuller structural pass on `PROJECT.md`
  (staging timeline, multi-mode → multi-pedal/bundle framing) is still pending,
  best folded in alongside the ChronoTron3 work.
