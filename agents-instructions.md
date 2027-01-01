# Agent Instructions

Hard rules for all AI agents working on this project. These override default behaviors and must be followed exactly.

## Git

- **Commit savepoints continuously — no confirmation needed.** Commit at every meaningful step, **including unverified, untested or unheard work**, so any state can be returned to or bisected by ear later. A stack of small uncommitted steps is the failure mode, not a premature commit. State the verification level honestly in the message (e.g. "savepoint, untested", "host-verified, not heard", "verified on hardware"). Commits go on the current feature branch only.
- **Only the main agent commits.** Subagents leave their work uncommitted and report; the main agent reviews and commits it, step by step, before starting the next step.
- **Never `git push`.** Only the user pushes.
- **Never add `Co-Authored-By` lines** to commit messages.

## Documentation is source of truth

The README and PROJECT.md are the user-facing references for NitroTron3 v0.5; for the unified pedal they are `docs/manual/manual.md` and the editor texts (`app/src/modules/*.ts`). They must reflect the **implemented** state of the code — never specced, planned, or future behavior.

- **README controls and LEDs tables** must match what the firmware actually does right now. If a control is not wired in the code, list it as "Unused" or "Reserved for X (not yet implemented)".
- **PROJECT.md Current Status** must list every completed milestone accurately. The **Next** line must reflect only the actual next steps, not already-completed work.
- **When to update docs (2027-01-01):** when the builder says so, and always for what a change makes wrong: a control, LED or behaviour described in the README, a manual or the editor is corrected together with the change. No routine documentation passes after every session.
- Use the full controls template (all 6 knobs, 3 switches with UP/MIDDLE/DOWN, 2 footswitches) even if some are unused. See AGENTS.md for the template.

## Decision-making

- **Fixes (2027-01-01).** Clear bugs are fixed right away, with the cause in plain words. Ask first, with concrete options, when a fix changes the sound or how the pedal is played.
- **Trivial tweaks.** For small numeric values or obvious choices (e.g., "should this constant be 5 or 6?"), just pick a reasonable value. Save questions for decisions that actually matter. The line: would the user care which option? If not, just pick one.

## Prototype-to-firmware translation

When translating from an HTML demo, simulation, or any higher-level prototype to firmware, explicitly identify every implicit assumption the prototype makes about its execution model. Common divergences:

- **Event-driven vs. polling:** A browser demo fires callbacks only on user interaction. Firmware polls ADC/GPIO every N ms and must distinguish "value changed since last poll" from "value differs from stored state." Any comparison needs a clear answer to: *changed compared to what?*
- **Infinite precision vs. ADC noise:** Simulated knobs have exact float values. Hardware ADC readings jitter. Every comparison needs a dead zone or threshold.
- **Instant state transitions vs. timing overlap:** A demo can atomically set five variables. Firmware state changes span multiple ticks — guard against intermediate states where half the update has run.

When writing an implementation plan from a prototype, add a **"Firmware translation"** section that lists each divergence and how the firmware handles it. If a mechanism "just works" in the prototype (e.g., dirty detection is implicit in event callbacks), flag it — that's exactly where bugs hide.

## Code conventions

- Shared code in `src/core/`, per-pedal code in `pedals/<pedal>/`, all documentation in `docs/`. See `docs/ARCHITECTURE.md`.
- Compile-time DSP constants live with each module's pedal (`pedals/nitrotron3/constants.h`, `pedals/chronotron3/modules/*_constants.h`, `pedals/nitrolab/modules/*_constants.h`); the unified pedal uses those files. Do not hand-edit values outside the tuning workflow unless explicitly asked.
- DaisySP is the preferred DSP library. The Huovilainen ladder and parabolic oscillator shaper are implemented directly because DaisySP does not ship them.
- Tuning mode is part of the main binary, not a separate build. No `#ifdef DEV_MODE` guards.
- Stages are incremental. When working on Stage N, assume stages 0 through N-1 are complete and tested. If unclear, ask the user.
- **Buffer reads indexed from a float must clamp at BOTH ends.** Wrapping only one way is not enough — float rounding can land the index exactly on `len` (`RingBuffer::ReadFrac`, fixed 2026-09-17). When adding a `DSY_SDRAM_BSS` slab, remember its neighbour is arbitrary data: a one-past-the-end read is undefined *audio*, not a crash, so it hides.
- **Intermittent fault → measure before theorising.** Use the serial diagnostics skill (`.agents/skills/serial-diag/`) to get a heartbeat + interrupt-time fault snapshot first. Never bolt recovery / auto-repair logic onto an unexplained fault — observe, don't intervene.
