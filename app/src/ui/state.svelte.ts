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

// ---- what the player does ----
/** A slot that waits for a restart shows a module the pedal does not play yet: nothing to send. */
const live = () => (link && editor.link === 'connected' && !model.waits(editor, editor.slot) ? link : null);
export function setKnob(i: number, raw: number) {
  model.setKnob(editor, i, raw);
  live()?.knob(i, model.bank(editor).playing.knobs[i]);
}
export function setSwitch(i: number, position: number) {
  model.setSwitch(editor, i, position);
  if (i === 2) link?.switchTo(2, position);
  else live()?.switchTo(i, position);
}
export function load(what: model.Loaded) {
  model.load(editor, what);
  live()?.load(what, model.bank(editor).playing);
}
export function save(n: 1 | 2) {
  if (!model.canSave(editor)) return;
  model.save(editor, n);
  live()?.save(n);
}
export function useModule(id: ModuleId) {
  model.useModule(editor, editor.slot, id);
  link?.choose();
}
export function setInstrument(i: Instrument) {
  editor.setup.instrument = i;
  link?.choose();
}
/** Forgets the changes that wait for a restart. */
export function undo() {
  link?.undo();
}
export function setSensitivity(id: ModuleId | 'all', db: number) {
  editor.setup.sensitivity[id] = db;
  link?.sensitivity(id, db);
}
