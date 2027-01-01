// The one state of the app, and everything the player can do to it. The rules are
// in lib/model.ts; with a pedal connected every action also goes there.
import { Link } from '../lib/link.ts';
import { fileName, toFile } from '../lib/backup.ts';
import * as model from '../lib/model.ts';
import { type Finder, usb, usbSupported, virtual } from '../lib/transport.ts';
import { MODULES, setting } from '../modules/index.ts';
import type { Instrument, ModuleId } from '../modules/types.ts';

export const editor: model.Editor = $state(model.newEditor());

/** k0..k5 knobs, s0..s2 switches, f0 / f1 footswitches, '' = none. */
export type ControlId = '' | `k${number}` | `s${number}` | `f${number}`;
export type Page = 'editor' | 'settings' | 'firmware';
export const view = $state({
  page: 'editor' as Page,
  /** on a phone the explanation covers part of the pedal: only after a tap */
  selected: (matchMedia('(max-width:760px)').matches ? '' : 'k0') as ControlId,
  /** why connecting failed, or what to do */ message: '',
  /** installed firmware */ version: '',
  mismatch: false,
  /** distance from the playing module's detection threshold in dB; null = it detects nothing */ level: null as number | null,
});

export const module = () => MODULES[editor.setup.modules[editor.slot]];
export const playing = () => {
  const p = model.bank(editor).playing;
  return setting(p.sw, p.knobs, editor.setup.instrument);
};

// ---- the pedal ----
/** ?pedal=virtual: the firmware running on this computer instead of a pedal (app/virtual.ts). */
export const isVirtual = new URLSearchParams(location.search).get('pedal') === 'virtual';
const finder: Finder = isVirtual ? virtual : usb;
export const canConnect = isVirtual || usbSupported();
let link: Link | null = null, close = () => {};
export const pedal = () => link;
/** How long a restarting pedal may take. */
const RESTART_MS = 15000, HELLO_MS = 3000;

async function attach(find: () => Promise<import('../lib/link.ts').Transport | null>, asked: boolean) {
  if (editor.link === 'connecting' || editor.link === 'connected' || editor.link === 'updating') return;
  const before = editor.link;
  let port;
  try {
    port = await find();
  } catch (e) {
    view.message = (e as Error).message;
    return;
  }
  if (!port) return;
  if (before === 'none') editor.link = 'connecting';
  const l = new Link(editor, port);
  const silent = setTimeout(() => {
    if (link !== l || editor.link === 'connected') return;
    if (asked) view.message = 'This pedal does not answer. It needs the firmware for this editor.';
    port.close();
  }, HELLO_MS);
  link = l;
  close = () => port.close();
  l.onReady = () => {
    clearTimeout(silent);
    steps = []; // a fresh start with what is on this pedal
    Object.assign(view, { message: '', version: l.version, mismatch: l.mismatch });
    if (view.page === 'settings') l.meter(true);
  };
  l.onMeter = (db) => (view.level = db);
  port.onClose = () => {
    clearTimeout(silent);
    if (link !== l) return;
    link = null;
    view.level = null;
    if (editor.link !== 'restarting' && editor.link !== 'updating') editor.link = 'none';
  };
  l.start();
}
export const connect = () => attach(finder.ask, true);
export function disconnect() {
  editor.link = 'none';
  close();
}
/** Opens a pedal the player allowed before; also when it is plugged in later. */
export function connectKnown() {
  attach(finder.known, false);
  (navigator as unknown as { serial?: EventTarget }).serial?.addEventListener('connect', () => attach(finder.known, false));
}
export function restart() {
  if (editor.link !== 'connected') return;
  link?.restart();
  waitForPedal();
}
/** It restarts and comes back by itself. */
function waitForPedal() {
  editor.link = 'restarting';
  const until = Date.now() + RESTART_MS;
  const again = async () => {
    if (editor.link !== 'restarting') return;
    if (Date.now() > until) {
      editor.link = 'none';
      view.message = 'The pedal did not come back. Unplug it, plug it in again and connect.';
      return;
    }
    if (!link) await attach(finder.known, false);
    setTimeout(again, 400);
  };
  setTimeout(again, 600);
}
/** Saves everything on the pedal as a file; returns its name. */
export function saveBackup(): string {
  const now = new Date(), a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([toFile(link!.backup(), view.version, now)], { type: 'application/json' }));
  a.download = fileName(now);
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
  return a.download;
}
// During an update the pedal leaves the serial port and comes back with the new firmware.
export function startUpdate() {
  link?.update();
  editor.link = 'updating';
}
/** comesBack: it was connected before the update. Else the player may have to connect it first. */
export function updateDone(comesBack: boolean) {
  if (editor.link !== 'updating' && editor.link !== 'none') return;
  if (comesBack) return waitForPedal();
  editor.link = 'none';
  const until = Date.now() + RESTART_MS;
  const again = async () => {
    if (editor.link === 'none') await attach(finder.known, false);
    if (editor.link === 'none' && Date.now() < until) setTimeout(again, 700);
  };
  setTimeout(again, 700);
}
export function show(page: Page) {
  if (view.page === page) return;
  view.page = page;
  view.level = null;
  if (editor.link === 'connected') link?.meter(page === 'settings');
}

// ---- undo: one step back at a time, for what was done here (not on the pedal itself) ----
type Step =
  | { what: 'knob'; key: string; i: number; from: number; turn: number }
  | { what: 'switch'; key: string; i: number; from: number }
  | { what: 'slot'; from: number }
  | { what: 'load'; key: string; before: model.Played }
  | { what: 'save'; key: string; before: model.Played; n: 1 | 2; preset: model.Sound; stored: string }
  | { what: 'modules'; modules: model.Setup['modules']; copies: model.Setup['copies'] };
const STEPS = 200;
let steps = $state.raw<Step[]>([]), turn = 0;
const keyOf = (slot: number) => model.bankKey(editor.setup.modules[slot], editor.setup.copies[slot]);
const slotOf = (s: Step) => ('key' in s ? [editor.slot, 0, 1, 2].find((i) => keyOf(i) === s.key) : editor.slot);
const remember = (s: Step) => (steps = [...steps.slice(1 - STEPS), s]);
/** A new turn of a knob begins: everything until the next one is one step. */
export const newTurn = () => turn++;
/** After a backup was restored. */
export const forgetSteps = () => (steps = []);
export const canStepBack = () => steps.some((s) => slotOf(s) !== undefined);
export function stepBack() {
  let s: Step | undefined, slot: number | undefined;
  while (slot === undefined) {
    s = steps.at(-1);
    if (!s) return;
    steps = steps.slice(0, -1);
    slot = slotOf(s); // its module is not loaded any more: nothing to undo
  }
  if (slot !== editor.slot) toSlot(slot);
  if (s!.what === 'slot') toSlot(s!.from);
  else if (s!.what === 'knob') turnKnob(s!.i, s!.from);
  else if (s!.what === 'switch') flip(s!.i, s!.from);
  else if (s!.what === 'load') playAgain(s!.before);
  else if (s!.what === 'save') {
    model.bank(editor).presets[s!.n - 1] = model.copy(s!.preset);
    live()?.playStored(s!.stored);
    live()?.save(s!.n);
    playAgain(s!.before);
  } else if (s!.what === 'modules') {
    Object.assign(editor.setup, { modules: [...s!.modules], copies: [...s!.copies] });
    link?.choose();
  }
}
function playAgain(p: model.Played) {
  const from = model.playAgain(editor, p), l = live();
  if (!l) return;
  l.load(p.loaded, from);
  p.playing.knobs.forEach((v, i) => Math.abs(v - from.knobs[i]) > 1e-6 && l.knob(i, v));
  p.playing.sw.forEach((v, i) => v !== from.sw[i] && l.switchTo(i, v));
}

// ---- what the player does ----
/** A slot that waits for a restart shows a module the pedal does not play yet: nothing to send. */
const live = () => (link && editor.link === 'connected' && !model.waits(editor, editor.slot) ? link : null);
export function setKnob(i: number, raw: number) {
  const from = model.bank(editor).playing.knobs[i], key = keyOf(editor.slot), last = steps.at(-1);
  if (from === raw) return;
  if (!(last?.what === 'knob' && last.turn === turn && last.i === i && last.key === key)) remember({ what: 'knob', key, i, from, turn });
  turnKnob(i, raw);
}
function turnKnob(i: number, raw: number) {
  model.setKnob(editor, i, raw);
  live()?.knob(i, model.bank(editor).playing.knobs[i]);
}
export function setSwitch(i: number, position: number) {
  const from = i === 2 ? editor.slot : model.bank(editor).playing.sw[i];
  if (from === position) return;
  remember(i === 2 ? { what: 'slot', from } : { what: 'switch', key: keyOf(editor.slot), i, from });
  if (i === 2) toSlot(position);
  else flip(i, position);
}
function toSlot(position: number) {
  model.setSwitch(editor, 2, position);
  link?.switchTo(2, position);
}
function flip(i: number, position: number) {
  model.setSwitch(editor, i, position);
  live()?.switchTo(i, position);
}
export function load(what: model.Loaded) {
  const b = model.bank(editor), before = model.played(b);
  model.load(editor, what);
  if (before.changed || JSON.stringify(before.loaded) !== JSON.stringify(b.loaded)) remember({ what: 'load', key: keyOf(editor.slot), before });
  live()?.load(what, model.bank(editor).playing);
}
export function save(n: 1 | 2) {
  if (!model.canSave(editor)) return;
  const b = model.bank(editor), preset = b.presets[n - 1], { modules, copies } = editor.setup;
  // the pedal cannot empty a preset: only an overwritten one comes back
  if (preset) {
    const stored = link!.stored(modules[editor.slot], copies[editor.slot], n);
    remember({ what: 'save', key: keyOf(editor.slot), before: model.played(b), n, preset: model.copy(preset), stored });
  }
  model.save(editor, n);
  live()?.save(n);
}
export function useModule(id: ModuleId) {
  const { modules, copies } = editor.setup;
  if (modules[editor.slot] === id) return;
  remember({ what: 'modules', modules: [...modules], copies: [...copies] });
  model.useModule(editor, editor.slot, id);
  link?.choose();
}
export function setInstrument(i: Instrument) {
  editor.setup.instrument = i;
  link?.choose();
}
/** Forgets the changes that wait for a restart. */
export function undo() {
  steps = steps.filter((s) => s.what !== 'modules');
  link?.undo();
}
export function setSensitivity(id: ModuleId | 'all', db: number) {
  editor.setup.sensitivity[id] = db;
  link?.sensitivity(id, db);
}
