// The editor's state and its rules, without any drawing. The rules are the
// firmware's (pedals/unified/harness.h, docs/HARNESS_CONCEPT.md):
//  - "Current" keeps every change. A loaded preset or example can be changed too,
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
}
export type Loaded = { from: 'current' } | { from: 'preset'; n: 1 | 2 } | { from: 'example'; n: number };
export interface Bank {
  current: Sound;
  presets: [Sound | null, Sound | null];
  loaded: Loaded;
  playing: Sound;
}
export interface Setup {
  modules: [ModuleId, ModuleId, ModuleId];
  instrument: Instrument;
  sensitivity: Record<ModuleId | 'all', number>;
}
export interface Pedal {
  setup: Setup;
  banks: Record<string, Bank>;
}
export interface Editor extends Pedal {
  /** 'none': exploring without a pedal */ link: 'none' | 'connected' | 'restarting';
  /** what the connected pedal runs since its last start */ running: { modules: ModuleId[]; instrument: Instrument };
  slot: number;
}
export const SENSITIVITY_MAX = 12; // dB, H_SENS_MAX_DB

const copy = (s: Sound): Sound => ({ knobs: [...s.knobs], sw: [s.sw[0], s.sw[1]] });
const same = (a: Sound, b: Sound) => a.sw[0] === b.sw[0] && a.sw[1] === b.sw[1] && a.knobs.every((v, i) => v === b.knobs[i]);

export function newPedal(): Pedal {
  const sensitivity = Object.fromEntries(['all', ...MODULE_IDS].map((k) => [k, 0])) as Setup['sensitivity'];
  const pedal: Pedal = { setup: { modules: ['bordun', 'sprawl', 'schism'], instrument: 'bass', sensitivity }, banks: {} };
  addBanks(pedal);
  return pedal;
}
export function newEditor(): Editor {
  const p = newPedal();
  return { ...p, link: 'none', running: { modules: [...p.setup.modules], instrument: p.setup.instrument }, slot: 0 };
}

// ---- module copies ----
/** 0 = the first Sprawl on the pedal, 1 = the second. */
const copyOf = (modules: ModuleId[], slot: number) => modules.slice(0, slot).filter((m) => m === modules[slot]).length;
const bankKey = (modules: ModuleId[], slot: number) => `${modules[slot]}/${copyOf(modules, slot)}`;
function addBanks(p: Pedal) {
  p.setup.modules.forEach((id, slot) => {
    const start: Sound = { knobs: [...MODULES[id].start], sw: [0, 0] };
    p.banks[bankKey(p.setup.modules, slot)] ??= { current: start, presets: [null, null], loaded: { from: 'current' }, playing: copy(start) };
  });
}
export const nameOf = (e: Editor, slot: number) => {
  const n = copyOf(e.setup.modules, slot);
  return MODULES[e.setup.modules[slot]].name + (n ? ` ${n + 1}` : '');
};
export const bank = (e: Editor, slot = e.slot) => e.banks[bankKey(e.setup.modules, slot)];

// ---- the playing sound ----
const keep = (b: Bank) => {
  if (b.loaded.from === 'current') b.current = copy(b.playing);
};
export function setKnob(e: Editor, i: number, raw: number) {
  const b = bank(e);
  b.playing.knobs[i] = clamp01(raw);
  keep(b);
}
export function setSwitch(e: Editor, i: number, position: number) {
  if (i === 2) {
    e.slot = position;
    return;
  }
  const b = bank(e);
  b.playing.sw[i] = position;
  keep(b);
}
const exampleSound = (id: ModuleId, n: number): Sound => copy(MODULES[id].examples[n]);
function original(e: Editor): Sound | null {
  const b = bank(e), l = b.loaded;
  return l.from === 'current' ? b.current : l.from === 'preset' ? b.presets[l.n - 1] : exampleSound(e.setup.modules[e.slot], l.n);
}
/** The loaded preset or example was changed and not saved. */
export function changed(e: Editor) {
  const o = original(e);
  return bank(e).loaded.from !== 'current' && !!o && !same(o, bank(e).playing);
}
export function load(e: Editor, what: Loaded) {
  const b = bank(e), before = b.loaded;
  b.loaded = what;
  const o = original(e);
  if (o) b.playing = copy(o);
  else b.loaded = before; // empty preset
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
}

// ---- setup ----
export function useModule(e: Editor, slot: number, id: ModuleId) {
  e.setup.modules[slot] = id;
  addBanks(e);
}
export const waits = (e: Editor, slot: number) => e.link !== 'none' && e.setup.modules[slot] !== e.running.modules[slot];
export const instrumentWaits = (e: Editor) => e.link !== 'none' && e.setup.instrument !== e.running.instrument;
export const restartWaits = (e: Editor) => instrumentWaits(e) || [0, 1, 2].some((s) => waits(e, s));
