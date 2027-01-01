// The connection to the pedal: the other end of pedals/unified/link.h, where the
// protocol is described. The pedal has the last word; what the player just did
// here is shown at once and not overwritten by an older answer. Modules and bass /
// guitar go to the pedal only together with the restart that applies them: until
// then they are the editor's alone, and a new connection shows the pedal's own.
import { MODULE_IDS, MODULES } from '../modules/index.ts';
import type { Instrument, ModuleId } from '../modules/types.ts';
import * as model from './model.ts';
import { addBanks, bank, bankKey, copy, type Editor, type Loaded, type Sound, waits } from './model.ts';

/** A USB port, or anything that behaves like one. */
export interface Transport {
  send(text: string): void;
  close(): void;
  onText: (text: string) => void;
  onClose: () => void;
}

const PROTOCOL = 1;
/** Order of ModuleId in pedals/unified/registry.h. */
const PEDAL_MODULES: ModuleId[] = ['bordun', 'sprawl', 'schism', 'armitage', 'mnemonic', 'vestige'];
const INSTRUMENTS: Instrument[] = ['bass', 'guitar'];
const COPIES = 3, SOUNDS_PER_COPY = 3, SOUND_BYTES = 40;
export const SOUND_COUNT = PEDAL_MODULES.length * COPIES * SOUNDS_PER_COPY;
/** An answer older than the last command is ignored for at most this long. */
const PATIENCE_MS = 600;
/** Turning a knob sends at most this often. */
const PACE_MS = 15;

// ---- Sound in the pedal's memory: 6 floats, tempo, aux, 2 x int16, sw1, sw2, valid, revision ----
const toBytes = (hex: string) => Uint8Array.from({ length: hex.length / 2 }, (_, i) => parseInt(hex.slice(2 * i, 2 * i + 2), 16));
const toHex = (b: Uint8Array) => Array.from(b, (v) => v.toString(16).padStart(2, '0')).join('');
export const isHex = (s: unknown, bytes: number): s is string => typeof s === 'string' && s.length === 2 * bytes && /^[0-9a-f]*$/.test(s);
export function readSound(hex: string): { sound: Sound; valid: boolean } {
  const b = toBytes(hex), v = new DataView(b.buffer);
  return { sound: { knobs: [0, 1, 2, 3, 4, 5].map((i) => v.getFloat32(4 * i, true)), sw: [b[36], b[37]], revision: b[39] }, valid: b[38] === 1 };
}
export function writeSound(s: Sound): string {
  const b = new Uint8Array(SOUND_BYTES), v = new DataView(b.buffer);
  s.knobs.forEach((k, i) => v.setFloat32(4 * i, k, true));
  [b[36], b[37], b[38]] = [s.sw[0], s.sw[1], 1];
  return toHex(b);
}
const floatHex = (x: number) => {
  const b = new Uint8Array(4);
  new DataView(b.buffer).setFloat32(0, x, true);
  return toHex(b);
};

export interface Backup {
  setup: string;
  sounds: string[];
}

export class Link {
  /** firmware version, once connected */
  version = '';
  /** the firmware and this editor describe different controls */
  mismatch = false;
  onReady: () => void = () => {};
  onMeter: (db: number | null) => void = () => {};
  onRefused: (what: string) => void = () => {};

  /** told to restart: what it still says no longer counts */
  private leaving = false;
  /** modules or instrument were chosen here and wait for the restart */
  private chosen = false;
  private n = 0;
  private sentAt = 0;
  private rest = '';
  private timer: ReturnType<typeof setTimeout> | undefined;
  private queued = new Map<string, string>();
  private setupHex = '';
  private sounds: string[] = [];
  private got = { identity: false, setup: false };
  private answers: { n: number; done: () => void }[] = [];

  constructor(private e: Editor, private port: Transport) {
    port.onText = (t) => this.receive(t);
  }
  start() {
    this.send('hello');
  }

  // ---- commands ----
  private send(command: string) {
    for (const c of this.queued.values()) this.write(c);
    this.queued.clear();
    clearTimeout(this.timer);
    this.timer = undefined;
    this.write(command);
  }
  private write(command: string) {
    this.sentAt = Date.now();
    this.port.send(`${++this.n} ${command}\n`);
  }
  /** Commands that come in a stream: only the latest of each key is sent. */
  private stream(key: string, command: string) {
    this.queued.set(key, command);
    this.sentAt = Date.now();
    this.timer ??= setTimeout(() => {
      this.timer = undefined;
      for (const c of this.queued.values()) this.write(c);
      this.queued.clear();
    }, PACE_MS);
  }
  knob(i: number, raw: number) {
    this.stream(`k${i}`, `k ${i} ${floatHex(raw)}`);
  }
  switchTo(i: number, position: number) {
    this.send(i === 2 ? `slot ${position}` : `s ${i} ${position}`);
  }
  load(what: Loaded, sound: Sound) {
    this.send(what.from === 'example' ? `play ${writeSound(sound)}` : `load ${what.from === 'current' ? 0 : what.n}`);
  }
  /** A preset as the pedal stores it, with the tapped tempo. */
  stored(id: ModuleId, copy: number, n: number) {
    return this.sounds[(PEDAL_MODULES.indexOf(id) * COPIES + copy) * SOUNDS_PER_COPY + n];
  }
  playStored(hex: string) {
    this.send(`play ${hex}`);
  }
  save(n: number) {
    this.send(`save ${n}`);
  }
  choose() {
    this.chosen = true;
  }
  /** Back to what the pedal runs. */
  undo() {
    const { setup, running } = this.e, stored = toBytes(this.setupHex);
    model.undo(this.e);
    this.chosen = false;
    // a backup may have stored another setup
    if (running.modules.some((m, i) => PEDAL_MODULES[stored[i]] !== m) || INSTRUMENTS[stored[3]] !== setup.instrument) this.setup();
  }
  private setup() {
    const s = this.e.setup;
    this.send(`setup ${s.modules.map((m) => PEDAL_MODULES.indexOf(m)).join(' ')} ${INSTRUMENTS.indexOf(s.instrument)}`);
  }
  sensitivity(id: ModuleId | 'all', db: number) {
    this.stream(`sens ${id}`, `sens ${id === 'all' ? PEDAL_MODULES.length : PEDAL_MODULES.indexOf(id)} ${db}`);
  }
  meter(on: boolean) {
    this.send(`meter ${on ? 1 : 0}`);
  }
  restart() {
    if (this.chosen) this.setup();
    this.send('restart');
    this.leaving = true;
  }
  update() {
    this.send('update');
    this.leaving = true;
  }

  // ---- backup ----
  backup(): Backup {
    return { setup: this.setupHex, sounds: [...this.sounds] };
  }
  /** Sends everything; the pedal changes nothing before the last line. */
  async restore(b: Backup) {
    this.chosen = false;
    let refused = '';
    const before = this.onRefused;
    this.onRefused = (what) => (refused = what);
    try {
      for (const c of ['rbegin', `rsetup ${b.setup}`, ...b.sounds.map((s, i) => `rsound ${i} ${s}`), `rend ${b.sounds.length}`]) {
        this.send(c);
        await this.answered();
        if (refused) throw new Error(`The pedal refused the backup (${refused}). Nothing was changed.`);
      }
    } finally {
      this.onRefused = before;
    }
  }
  private answered() {
    const n = this.n;
    return new Promise<void>((resolve, reject) => {
      const late = setTimeout(() => reject(new Error('The pedal does not answer.')), 3000);
      this.answers.push({
        n,
        done: () => {
          clearTimeout(late);
          resolve();
        },
      });
    });
  }

  // ---- answers ----
  private receive(text: string) {
    if (this.leaving) return;
    const lines = (this.rest + text).split('\n');
    this.rest = lines.pop()!.slice(-1000);
    const plays = lines.filter((l) => l.startsWith('P ')).length;
    let seen = 0;
    for (const l of lines) {
      const w = l.trim().split(' ');
      if (w[0] === 'P' && ++seen < plays) continue; // only the latest counts
      this.line(w);
    }
  }
  private line(w: string[]) {
    const e = this.e;
    switch (w[0]) {
      case 'I': {
        const v = w.slice(3).map(Number);
        this.version = w[2];
        this.mismatch = Number(w[1]) !== PROTOCOL || PEDAL_MODULES.some((id, i) => v[7 + i] !== MODULES[id].revision);
        e.running = { modules: [0, 2, 4].map((i) => PEDAL_MODULES[v[i]]), copies: [v[1], v[3], v[5]], instrument: INSTRUMENTS[v[6]] };
        this.got = { identity: Number(w[1]) === PROTOCOL && e.running.modules.every(Boolean), setup: false };
        // nothing of another pedal, or of trying things out without one, may remain
        for (const b of Object.values(e.banks)) Object.assign(b, { loaded: { from: 'current' }, changed: false });
        break;
      }
      case 'U': {
        if (!isHex(w[1], 15)) break;
        this.setupHex = w[1];
        this.got.setup = true;
        if (this.stale(this.n)) break; // a newer choice is on its way
        const b = new Int8Array(toBytes(w[1]).buffer), id = (i: number) => PEDAL_MODULES[b[i]];
        e.setup.sensitivity.all = b[4];
        PEDAL_MODULES.forEach((m, i) => (e.setup.sensitivity[m] = b[5 + i]));
        if (this.chosen) break;
        e.setup.modules = [id(0), id(1), id(2)];
        e.setup.instrument = INSTRUMENTS[b[3]];
        e.setup.copies = [b[11], b[12], b[13]];
        addBanks(e);
        break;
      }
      case 'B': {
        const i = Number(w[1]);
        if (!isHex(w[2], SOUND_BYTES) || !(i >= 0 && i < SOUND_COUNT)) break;
        this.sounds[i] = w[2];
        const { sound, valid } = readSound(w[2]), j = i % SOUNDS_PER_COPY, c = Math.floor(i / SOUNDS_PER_COPY);
        const key = bankKey(PEDAL_MODULES[Math.floor(c / COPIES)], c % COPIES);
        if (!valid && !e.banks[key]) break;
        const start = { knobs: [...MODULES[PEDAL_MODULES[Math.floor(c / COPIES)]].start], sw: [0, 0] as [number, number] };
        const b = (e.banks[key] ??= { current: start, presets: [null, null], loaded: { from: 'current' }, playing: copy(start), changed: false });
        if (j) b.presets[j - 1] = valid ? sound : null;
        else {
          b.current = valid ? sound : start;
          if (b.loaded.from === 'current') b.playing = copy(b.current);
        }
        break;
      }
      case 'P':
        this.playing(w);
        break;
      case 'M':
        this.onMeter(w[1] === '-' ? null : Number(w[1]) / 10);
        break;
      case 'E':
        this.onRefused(w.slice(2).join(' '));
        break;
    }
  }
  /** Something was sent that this answer does not know yet. */
  private stale(ack: number) {
    return (ack < this.n || this.queued.size > 0) && Date.now() - this.sentAt < PATIENCE_MS;
  }

  private playing(w: string[]) {
    const e = this.e, ack = Number(w[1]), slot = Number(w[2]), from = Number(w[3]);
    // the working sound is stored without a B line of its own: keep the backup complete
    if (from === 0 && isHex(w[5], SOUND_BYTES)) {
      this.sounds[(PEDAL_MODULES.indexOf(e.running.modules[slot]) * COPIES + e.running.copies[slot]) * SOUNDS_PER_COPY] = w[5];
    }
    this.answers = this.answers.filter((a) => (a.n <= ack ? (a.done(), false) : true));
    if (!this.got.identity || !this.got.setup || !isHex(w[5], SOUND_BYTES)) return;
    if (e.link !== 'connected') {
      e.link = 'connected';
      this.onReady();
    }
    if (this.stale(ack)) return;
    if (e.slot !== slot) e.slot = slot;
    if (waits(e, slot)) return; // the editor shows the module that comes after the restart
    const b = bank(e), { sound } = readSound(w[5]);
    b.playing.knobs = sound.knobs;
    b.playing.sw = sound.sw;
    b.changed = w[4] === '1';
    if (from === 0) {
      b.loaded = { from: 'current' };
      b.current = copy(sound);
    } else if (from < 3) b.loaded = { from: 'preset', n: from as 1 | 2 };
    else if (b.loaded.from !== 'example') b.loaded = { from: 'example', n: -1 };
  }
}
if (PEDAL_MODULES.some((m) => !MODULE_IDS.includes(m))) throw new Error('modules');
