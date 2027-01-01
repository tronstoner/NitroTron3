// The editor's state and its rules, without any drawing. The rules are the
// firmware's (pedals/unified/harness.h, docs/HARNESS_CONCEPT.md):
//  - Preset 0 ("current" here) keeps every change. A loaded preset or example can be changed too,
//    but only until something else is loaded, unless it is saved.
//  - Sounds belong to a module copy (Sprawl, Sprawl 2), not to an SW3 position.
//  - Modules and bass / guitar are read when the pedal starts. Changing them
//    never restarts the pedal: they wait until the player restarts it.
import { MODULE_IDS, MODULES } from '../modules/index.ts';
import type { Instrument, ModuleId } from '../modules/types.ts';
import { clamp01 } from './knob.ts';

export interface Sound {
  knobs: number[];
  sw: [number, number];
  /** control revision of the module when it was saved; missing = the present one */
  revision?: number;
}
/** example n = -1: an example the pedal was already playing when the editor connected */
export type Loaded = { from: 'current' } | { from: 'preset'; n: 1 | 2 } | { from: 'example'; n: number };
export interface Bank {
  current: Sound;
  presets: [Sound | null, Sound | null];
  loaded: Loaded;
  playing: Sound;
  /** the loaded preset or example was changed and not saved */
  changed: boolean;
}
export interface Setup {
  modules: [ModuleId, ModuleId, ModuleId];
  /** which copy of its module's sounds a slot holds: Sprawl = 0, Sprawl 2 = 1 */
  copies: [number, number, number];
  instrument: Instrument;
  sensitivity: Record<ModuleId | 'all', number>;
}
export interface Running {
  modules: ModuleId[];
  copies: number[];
  instrument: Instrument;
}
export interface Editor {
  setup: Setup;
  banks: Record<string, Bank>;
  /** 'none': exploring without a pedal */
  link: 'none' | 'connecting' | 'connected' | 'restarting' | 'updating';
  /** what the connected pedal runs since its last start */
  running: Running;
  slot: number;
}
export const SENSITIVITY_MAX = 12; // dB, H_SENS_MAX_DB

export const copy = (s: Sound): Sound => ({ knobs: [...s.knobs], sw: [s.sw[0], s.sw[1]] });
const same = (a: Sound, b: Sound) => a.sw[0] === b.sw[0] && a.sw[1] === b.sw[1] && a.knobs.every((v, i) => v === b.knobs[i]);

export function newEditor(): Editor {
  const sensitivity = Object.fromEntries(['all', ...MODULE_IDS].map((k) => [k, 0])) as Setup['sensitivity'];
  const setup: Setup = { modules: ['bordun', 'sprawl', 'schism'], copies: [0, 0, 0], instrument: 'bass', sensitivity };
  const e: Editor = { setup, banks: {}, link: 'none', running: { modules: [...setup.modules], copies: [0, 0, 0], instrument: 'bass' }, slot: 0 };
  addBanks(e);
  return e;
}

// ---- module copies ----
export const bankKey = (id: ModuleId, copy: number) => `${id}/${copy}`;
export function addBanks(e: Editor) {
  e.setup.modules.forEach((id, slot) => {
    const start: Sound = { knobs: [...MODULES[id].start], sw: [0, 0] };
    e.banks[bankKey(id, e.setup.copies[slot])] ??= {
      current: start,
      presets: [null, null],
      loaded: { from: 'current' },
      playing: copy(start),
      changed: false,
    };
  });
}
export const nameOf = (e: Editor, slot: number) => MODULES[e.setup.modules[slot]].name + (e.setup.copies[slot] ? ` ${e.setup.copies[slot] + 1}` : '');
export const bank = (e: Editor, slot = e.slot) => e.banks[bankKey(e.setup.modules[slot], e.setup.copies[slot])];

const unused = (b: Bank, id: ModuleId) => !b.presets[0] && !b.presets[1] && same(b.current, { knobs: MODULES[id].start, sw: [0, 0] });
/** Which copy each slot gets: AssignCopies() in harness.h. */
function assignCopies(e: Editor, before: { modules: ModuleId[]; copies: number[] }) {
  const { modules, copies } = e.setup, none = -1;
  const taken = (slot: number, c: number) => modules.some((m, o) => o !== slot && m === modules[slot] && copies[o] === c);
  const lowest = (slot: number) => [0, 1, 2].find((c) => !taken(slot, c))!;
  modules.forEach((m, s) => (copies[s] = m === before.modules[s] ? before.copies[s] : none));
  modules.forEach((m, s) => {
    if (copies[s] === none && attached(e) && m === e.running.modules[s] && !taken(s, e.running.copies[s])) copies[s] = e.running.copies[s];
  });
  modules.forEach((_, s) => {
    if (copies[s] === none) copies[s] = lowest(s);
  });
  modules.forEach((m, s) => {
    const b = e.banks[bankKey(m, copies[s])], c = lowest(s);
    if ((!b || unused(b, m)) && c < copies[s]) copies[s] = c;
  });
}

// ---- the playing sound ----
function keep(e: Editor) {
  const b = bank(e);
  if (b.loaded.from === 'current') b.current = copy(b.playing);
  else {
    const o = original(e);
    b.changed = !!o && !same(o, b.playing);
  }
}
export function setKnob(e: Editor, i: number, raw: number) {
  const b = bank(e);
  b.playing.knobs[i] = clamp01(raw);
  keep(e);
}
export function setSwitch(e: Editor, i: number, position: number) {
  if (i === 2) {
    e.slot = position;
    return;
  }
  const b = bank(e);
  b.playing.sw[i] = position;
  keep(e);
}
export const exampleSound = (id: ModuleId, n: number): Sound | null => (MODULES[id].examples[n] ? copy(MODULES[id].examples[n]) : null);
function original(e: Editor): Sound | null {
  const b = bank(e), l = b.loaded;
  return l.from === 'current' ? b.current : l.from === 'preset' ? b.presets[l.n - 1] : exampleSound(e.setup.modules[e.slot], l.n);
}
export function load(e: Editor, what: Loaded) {
  const b = bank(e), before = b.loaded;
  b.loaded = what;
  const o = original(e);
  if (o) {
    b.playing = copy(o);
    b.changed = false;
  } else b.loaded = before; // empty preset
}
/** What plays in a slot, to return to it later (undo). */
export type Played = Pick<Bank, 'loaded' | 'playing' | 'changed'>;
export const played = (b: Bank): Played => ({ loaded: b.loaded, playing: copy(b.playing), changed: b.changed });
/** Returns to it; gives the sound it was made from, which still has to be changed to it. */
export function playAgain(e: Editor, p: Played): Sound {
  const b = bank(e);
  b.loaded = p.loaded;
  const from = copy(original(e) ?? p.playing);
  b.playing = copy(p.playing);
  b.changed = p.changed;
  if (p.loaded.from === 'current') b.current = copy(p.playing);
  return from;
}
export const canSave = (e: Editor) => e.link === 'connected' && !waits(e, e.slot);
/** Saving over a different sound needs a second click. */
export const overwrites = (e: Editor, n: 1 | 2) => {
  const p = bank(e).presets[n - 1];
  return !!p && !same(p, bank(e).playing);
};
export function save(e: Editor, n: 1 | 2) {
  if (!canSave(e)) return;
  const b = bank(e);
  b.presets[n - 1] = copy(b.playing);
  b.loaded = { from: 'preset', n };
  b.changed = false;
}

// ---- setup ----
export function useModule(e: Editor, slot: number, id: ModuleId) {
  // with a pedal all changes reach it at once, with the restart: counted from what it runs
  const from = attached(e) ? e.running : e.setup, before = { modules: [...from.modules], copies: [...from.copies] };
  e.setup.modules[slot] = id;
  assignCopies(e, before);
  addBanks(e);
}
/** Modules and instrument as the pedal runs them. */
export function undo(e: Editor) {
  const r = e.running;
  Object.assign(e.setup, { modules: [...r.modules], copies: [...r.copies], instrument: r.instrument });
  addBanks(e);
}
const attached = (e: Editor) => e.link === 'connected' || e.link === 'restarting';
export const waits = (e: Editor, slot: number) =>
  attached(e) && (e.setup.modules[slot] !== e.running.modules[slot] || e.setup.copies[slot] !== e.running.copies[slot]);
export const instrumentWaits = (e: Editor) => attached(e) && e.setup.instrument !== e.running.instrument;
export const restartWaits = (e: Editor) => instrumentWaits(e) || [0, 1, 2].some((s) => waits(e, s));
/** Saved when a control of this module had another job. */
export const isOlder = (e: Editor, s: Sound | null) => !!s && s.revision !== undefined && s.revision !== MODULES[e.setup.modules[e.slot]].revision;
