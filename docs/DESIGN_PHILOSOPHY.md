# Design Philosophy

How this project is built and how agents work in it. Read this before any
work, together with `agents-instructions.md` (git / docs / process rules).
These are the builder's rules, distilled from many sessions. Where a rule has
a reason, the reason matters as much as the rule.

Consolidated 2026-10-03 from the agents' notes; open points settled 2026-10-07.

---

## 1. The ear decides

- The builder's ears are the authority. A spec, a plan, a drawing, a model or
  a theory is context, never the verdict. When live feedback and the spec
  disagree, the feedback wins.
- Nothing that looks right on paper is right until it is heard. Never drop or
  replace something the builder has heard because of how it looks.
- Ask "what are you hearing?", not "the spec says…".
- The builder is an industrial / noise artist. Metallic, inharmonic, clangy,
  harsh, self-oscillating results are usually the point. Don't warn about
  them; don't explain music theory to him.

## 2. No precautionary audio processing

- We solve audio problems **when we hear them**. No filter, limiter,
  normalisation, smoothing, high-pass, "so it doesn't get muddy / too loud"
  stage goes in by default. Precaution engineers away the happy accidents.
- Discussing such an option is fine; building it unasked is not.
- Be cautious about **broken code** (crashes, overruns, unwritten reads,
  non-finite samples, clicks from bugs), never about **the sound**.
- When the builder describes a mechanism, build exactly that, minimally.
  Saturators: drive hard, compensate with a FIXED post trim (never 1/drive —
  that undoes the saturation). "Reacts to dynamics" = the raw level drives
  the nonlinearity; normalising the input kills it.

## 3. Sacrosanct

- **Clean bypass / dry path:** passes completely unaltered, end to end. Never
  process the summed output; any taming acts on the wet signal alone, before
  the sum.
- **The builder's EQ** (and any tone surface he has dialled): never touched to
  fix an unrelated problem. Solve it on the wet output or in a separate stage.
- **Gain staging is relative.** A pedal sits in a chain (bass, guitar, synth).
  There is no absolute "too loud", no output ceiling. Tame feedback relative
  to the signal, inside the loop (e.g. a build-up ducker).
- **Tuned, working DSP** is near-sacrosanct: no "improvements" or refactors
  without a grounded, hardware-verifiable reason, stated up front.
- **Approved values are locked.** When code moves to a new context, keep them
  exactly; don't "compensate" without asking.

## 4. Nothing hidden

- Every choice in a change is shown before it is built: how each value is
  picked (fixed / random / per loop / per event / by position), its range,
  and anything **carried over from older code**. Nothing the builder hasn't
  seen goes in. He can only judge by ear what he knows exists.
- Randomness that changes what a control position plays is always declared
  up front. (Random per-loop rotations were hidden once and cost days; they
  are now wanted — but out in the open.)
- Emergent side effects (a mechanism that audibly does more than was asked)
  are flagged plainly and first, never as a footnote.
- Test tools (benches, simulations, DIAG logs) model what the pedal actually
  does, or say plainly what they don't. A test of something the pedal can't
  play is worthless.

## 5. Discuss, then build

- A **question, a suggestion request or a problem report is not a go.**
  Answer with the diagnosis and the options, then wait. Only a pick ("1, 4,
  5", "do it", "go", "yes" to a concrete proposal) is a go. Momentum is not
  consent.
- When offering options, stop and let him pick — never "I recommend A" and
  apply A in the same turn.
- When he states a requirement or a no-go (e.g. in ratings), it goes into the
  very next build — don't defer it as a "known gap".
- Once a plan is agreed, execute it without re-confirming each step.
- Implement only what is named. Adjacent ideas are offered as one short
  opt-in suggestion, never folded into the diff.
- Numeric values inside an agreed change: pick a sensible value, but NAME it
  in the plan before building (never a hidden choice).

## 6. Tuning

- A complaint about amount, speed, length or frequency is a **constant**, not
  a model. Find the dial, move it, name it. Rewrite a mechanism only when he
  says the model is wrong.
- One behavioural change per build, so a regression has one cause — unless he
  pre-batches several related tunings in one message.
- Bold jumps: bracket the range decisively and let his ear pull it back; no
  timid creeping.
- Taper vocabulary: "more detail / finer / more sensitive around noon" = more
  RESOLUTION there (curve exponent > 1), not more effect. Confirm the
  direction in one line when ambiguous.
- Give concrete levers to tune by ear; don't pile on DSP theories or new
  signal-path stages. If the cause is unknown, say so and measure.
- Read the whole signal path before diagnosing; a hidden inherited stage can
  confound every judgement.
- A constant sized for an abandoned model is a bug, not a taste call.

## 7. Rhythm (vestige K3 and similar)

- A Euclidean pattern only means something against a reference (a straight
  pulse or another layer). Layers interlock; no master / slave beat; rhythm
  becomes timbral colour.
- Rests are not a voice: they make a second voice perceivable (ducking, or
  negative space).
- Rotation is part of the rhythm. Stutters land on the 1; rests must stay
  audible (never swallowed by stutters).
- Rolling = cycles that do not divide the bar.
- Never protect / exempt the downbeat (step 1) in glitch placement.
- Add, don't replace: a rhythm he has heard stays selectable.
- To pick patterns, log exactly what plays (DIAG) and let him rate; lock in
  only what he rated.

## 8. Real-world signal

- Input levels are low and instrument-dependent: passive bass ~0.02–0.1,
  guitar ~0.0015–0.03 (fast env). Onset / trigger thresholds default VERY low.
- One firmware for bass and guitar: tune agnostically or adaptively, no
  instrument-specific builds. The only exception is the bass / guitar setting of
  Bordun and Schism (pitch tracking, envelope, filter ranges; 2027-01-01).
- Anything that depends on the real instrument (gates, onsets, envelopes):
  log on hardware early; host models (sines) miss real-signal behaviour.

## 9. Faults

- Intermittent fault → DIAG serial log first, read it before naming a cause.
- Never auto-recover from an unexplained fault; observe, don't intervene.
- `isfinite` is not sanity — check magnitude too. Host harnesses can't see
  memory-layout bugs.
- Present a mechanism as a hypothesis until reproduced.

## 10. Working rhythm

- The development PHASE decides speed and depth — see `WORKING_PHASES.md`
  (name the phase in every working reply; if unsure, ask).

- Short replies, one step at a time (ADHD). Confirm intent on pasted content.
- While he tests on hardware, the flashable binary does not change; name the
  exact build (hash) to flash. Minimal messages during tests.
- **Prototype, don't productise.** In research / exploration / discovery,
  agents spend NO time on tests: no new behaviour tests, no updating old
  ones per iteration. Tests that model an abandoned behaviour are skipped or
  guarded, not rewritten. Only the existing safety checks (crashes, overruns,
  unwritten reads, non-finite samples) keep running. Hardening with tests
  happens only when he says an idea is locked in ("lock it in"). Making a
  prototype production-ready too early kills the project.
  This is about sound and exploration. Storage, USB, the editor connection and
  firmware updates are always tested: a fault there costs a player their sounds
  or their pedal (2027-01-01).
- Iteration speed matters: when only data changes (e.g. a rhythm set), no
  plumbing in between.
- Builds: build WITHOUT DIAG and hand over the flash task of the pedal being
  worked on (unified: `task flash-unified`; ChronoTron3:
  `task flash-chronotron3`); DIAG only when a serial log is actually needed.

## 11. Process (see agents-instructions.md for the full rules)

- Commit savepoints at every step, also unverified work, stating the
  verification level. Never push; never touch `main`; never bypass signing.
- Never revert or discard work without explicit confirmation; on an
  ambiguous "revert", state target and scope first.
- Docs are updated when he says so, and always for what a change makes wrong
  (`agents-instructions.md`).

## 12. Touch env — the standard envelope model

Any envelope that moves a timbre target in any module is a **touch env**
(named 2026-11-05). Principle: the player controls the string's vibration,
and the effect follows it over the whole note. Loudness is never measured at
the trigger and locked ("note + velocity" thinking is out). Muting a note
softly or turning the instrument's volume down is a playing gesture.

Structure (bipolar knob, noon in the middle):
- **CCW = pluck (decay)**, fast at full CCW → slow at noon. **CW = swell
  (rise)**, slow at full CW.
- Two envelopes, pluck and swell, always run and are both retriggered by
  every onset. The knob only sets their times and a blend weight. So the same
  knob position always gives the same result: no side state, no hysteresis.
- **Morph zone noon → ~1:00:** the pluck fades out and the fastest swell fades
  in. There is no jump at noon, and the dead fast-rise region gets a job.
- **Live dynamics:** a level follower L on a dB scale acts continuously.
  - Pluck: openness = min(envelope, L_d). L_d rises with the playing at once
    and falls with a release proportional to the envelope time, so a mute on a
    long pluck closes damped, not cut.
  - Swell: openness = envelope × a soft gate on L, so only a mute or the volume
    knob collapses it.
- One openness drives all targets of the module. By default each target
  travels its full range (bottom ↔ knob value).
- **Optional per target: time-scaled travel.** Slow envelopes travel far,
  fast ones short (depth scales with envelope time). It is a property of the
  target, not of the envelope. Currently only SPECTRAL density (K2) uses it.

Implementation: NitroLab explorer K4 (SW3 MID FM + tables, FM LAB 2-OP / SPECTRAL / ADDITIVE)
(`TouchEnvUpdate` / `TouchOpenUpdate`; SPECTRAL density travel `SpecTravel` in `pedals/nitrolab/modules/explorer.h`).
Values live in `explorer_constants.h` (`EXP_SPEC_DYN_*`, `EXP_SPEC_MORPH_ZONE`,
`EXP_SPEC_ENV_DEPTH_*`).

## 13. Judgement, priorities, copy

Locked in 2027-01-01, from the retrospective on the unified pedal and editor.

- **Weigh in.** There is enough context and direction to decide most things.
  Decide, in line with these documents, and report it. Don't swing between
  doing everything unasked and asking about everything.
- **Report decisions, not details.** After a stretch of work, name the few
  choices that are not obvious or may not fit this philosophy, and anything
  replaced, dropped or added. Leave out what would not change his mind.
- **Priorities.** Unimportant leftovers and work in progress never become
  topics, features or documentation in depth (the NitroLab test mute, the PLL
  settings one by one). Resolve them quietly in line with the concept.
- **Code is not intent.** What a module does in the lab or an older pedal may be
  a test tool. Check the concept and the last integrated version before it
  becomes a feature, a label or a manual entry.
- **Copy has a direction already:** the builder's introduction and module texts.
  Keep their tone, philosophy and inspirational references (FreqBox, Memory Man,
  Ray Gun Youth ...). When facts change, adjust those texts, don't replace them,
  and tell him what changed. The same goes for the look: no art or copy
  direction outside the established one.
- **His texts are never cut, shortened or swapped (2027-01-01):** the README overview
  (modules, signal-chain philosophy) and the manual's introduction are two texts of
  their own. "Shorter" or "less detail" never means them. Only wrong facts are changed,
  and every changed sentence is shown to him.
- **Fix the class, not the instance.** A complaint about one label, value or
  sentence covers all of its kind.
- **Contradicting documents:** name the contradiction and resolve it with him;
  don't silently pick a side.
- **Don't block him.** The main agent stays free to talk. Work that takes longer
  than a few minutes (builds, test runs, research, documentation, separate
  features) goes to subagents, in parallel where the files don't overlap. While
  he tests on the pedal, nobody rebuilds or changes what he is flashing.
- **Checking in proportion (2027-01-01).** After a small change only what it touches is
  checked, in seconds. The full test runs belong before a release, in the background.
  He never waits for a test to get an answer.
- **Going online:** he pushes the feature branch and merges it into `main` with a pull
  request on GitHub. Agents never move `main`.
