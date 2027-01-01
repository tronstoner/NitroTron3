// The editor's connection (src/lib/link.ts) against the real pedal firmware running on this computer.
import { Link, readSound, type Transport, writeSound } from '../src/lib/link.ts';
import * as model from '../src/lib/model.ts';

const repo = new URL('../../', import.meta.url).pathname;
const build = await new Deno.Command('tools/virtual-pedal.sh', { cwd: repo, stderr: 'inherit' }).output();
const program = repo + new TextDecoder().decode(build.stdout).trim();
const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));
const is = (what: string, ok: boolean) => {
  if (!ok) throw new Error(what);
};
const near = (a: number, b: number) => Math.abs(a - b) < 1e-6;

/** One power-on. */
class Pedal {
  child;
  input;
  code: Promise<number>;
  port: Transport = { send: (t) => this.write(t), close: () => {}, onText: () => {}, onClose: () => {} };
  /** delays what the pedal says, like a slow connection */ delay = 0;
  constructor(flash: string) {
    this.child = new Deno.Command(program, { args: [flash], stdin: 'piped', stdout: 'piped', stderr: 'null' }).spawn();
    this.input = this.child.stdin.getWriter();
    const d = new TextDecoder();
    this.code = (async () => {
      for await (const b of this.child.stdout) {
        const t = d.decode(b);
        this.delay ? setTimeout(() => this.port.onText(t), this.delay) : this.port.onText(t);
      }
      return (await this.child.status).code;
    })();
  }
  write(t: string) {
    this.input.write(new TextEncoder().encode(t)).catch(() => {});
  }
  async off() {
    await this.input.close().catch(() => {});
    await this.code;
  }
}
async function on(flash: string) {
  const p = new Pedal(flash), e = model.newEditor(), l = new Link(e, p.port);
  l.start();
  for (let i = 0; i < 40 && e.link !== 'connected'; i++) await sleep(50);
  is('connects', e.link === 'connected' && l.version === 'virtual' && !l.mismatch);
  return { p, e, l };
}
const test = (name: string, f: (flash: string) => Promise<void>) =>
  Deno.test({
    name,
    sanitizeOps: false,
    sanitizeResources: false,
    fn: async () => {
      const flash = await Deno.makeTempFile();
      await Deno.remove(flash);
      try {
        await f(flash);
      } finally {
        await Deno.remove(flash).catch(() => {});
      }
    },
  });

test('knobs in both directions, also on a slow connection', async (flash) => {
  const { p, e, l } = await on(flash);
  model.setKnob(e, 1, 0.81);
  l.knob(1, 0.81);
  await sleep(150);
  is('kept', near(model.bank(e).playing.knobs[1], 0.81));
  p.write('!knob 1 0.2\n!sw 0 2\n');
  await sleep(200);
  is('pedal turns the editor', near(model.bank(e).playing.knobs[1], 0.2) && model.bank(e).playing.sw[0] === 2);
  // a drag must never jump back to an older answer
  p.delay = 60;
  let back = 0;
  for (let i = 0; i <= 60; i++) {
    const v = i / 60;
    if (model.bank(e).playing.knobs[0] < (i - 1) / 60 - 0.001 && i > 0) back++;
    model.setKnob(e, 0, v);
    l.knob(0, v);
    await sleep(8);
  }
  await sleep(900);
  is(`no jumps back (${back})`, back === 0 && near(model.bank(e).playing.knobs[0], 1));
  await p.off();
});
test('presets, examples and the module switch', async (flash) => {
  const { p, e, l } = await on(flash);
  model.setKnob(e, 0, 0.3);
  l.knob(0, 0.3);
  model.save(e, 1);
  l.save(1);
  model.load(e, { from: 'example', n: 1 });
  l.load({ from: 'example', n: 1 }, model.bank(e).playing);
  await sleep(200);
  is('example', model.bank(e).loaded.from === 'example' && !model.bank(e).changed && near(model.bank(e).playing.knobs[4], 0.2));
  p.write('!knob 4 0.9\n');
  await sleep(200);
  is('changed on the pedal', model.bank(e).changed);
  model.load(e, { from: 'preset', n: 1 });
  l.load({ from: 'preset', n: 1 }, model.bank(e).playing);
  await sleep(200);
  is('preset', near(model.bank(e).playing.knobs[0], 0.3) && !model.bank(e).changed && model.bank(e).loaded.from === 'preset');
  p.write('!sw 2 2\n');
  await sleep(200);
  is('switch moved on the pedal', e.slot === 2);
  await p.off();
});
test('footswitches on the pedal show in the editor', async (flash) => {
  const { p, e } = await on(flash);
  const foot = async (a: number, b: number, ms: number) => {
    p.write(`!foot 0 ${a}\n!foot 1 ${b}\n`);
    await sleep(ms);
  };
  await foot(1, 1, 150);
  await foot(0, 0, 200); // preset mode
  await foot(0, 1, 1700);
  await foot(0, 0, 300); // hold: save to preset 2
  is('saved', model.bank(e).loaded.from === 'preset' && !!model.bank(e).presets[1]);
  await p.off();
});
test('setup waits for the restart and survives it', async (flash) => {
  let { p, e, l } = await on(flash);
  model.useModule(e, 0, 'vestige');
  l.choose();
  e.setup.instrument = 'guitar';
  l.choose();
  l.sensitivity('all', -5);
  l.sensitivity('sprawl', 9);
  await sleep(300);
  is('waits', model.waits(e, 0) && model.instrumentWaits(e) && e.running.modules[0] === 'bordun' && e.setup.sensitivity.sprawl === 9);
  l.restart();
  is('restarts', (await p.code) === 10);
  ({ p, e, l } = await on(flash));
  is('runs', e.running.modules[0] === 'vestige' && e.running.instrument === 'guitar' && !model.restartWaits(e) && e.setup.sensitivity.all === -5);
  l.update();
  is('update mode', (await p.code) === 11);
});
test('without a restart the pedal keeps its setup; undo and a new connection show it', async (flash) => {
  const { p, e, l } = await on(flash), stored = l.backup().setup;
  model.setKnob(e, 0, 0.3);
  l.knob(0, 0.3);
  model.useModule(e, 0, 'vestige');
  e.setup.instrument = 'guitar';
  l.choose();
  l.sensitivity('all', 3); // the pedal answers with its setup
  await sleep(900);
  is('still chosen', model.waits(e, 0) && model.instrumentWaits(e) && e.setup.sensitivity.all === 3);
  l.undo();
  is('undone', !model.restartWaits(e) && e.setup.modules[0] === 'bordun' && e.setup.instrument === 'bass' && e.setup.sensitivity.all === 3);
  is('sound kept', near(model.bank(e).playing.knobs[0], 0.3));
  model.useModule(e, 1, 'armitage');
  l.choose();
  const again = new Link(e, p.port); // the same editor, connected again
  again.start();
  await sleep(1200);
  is('the pedal counts', !model.restartWaits(e) && e.setup.modules[1] === 'sprawl' && again.backup().setup.slice(0, 8) === stored.slice(0, 8));
  await p.off();
});
test('another pedal: nothing of the first one remains', async (flash) => {
  const { p, e, l } = await on(flash), second = await Deno.makeTempFile();
  await Deno.remove(second);
  for (const slot of [0, 1]) {
    model.setSwitch(e, 2, slot);
    l.switchTo(2, slot);
    model.setKnob(e, 0, 0.77);
    l.knob(0, 0.77);
    await sleep(60);
    model.save(e, 1);
    l.save(1);
    await sleep(60);
  }
  await sleep(300);
  await p.off();
  const q = new Pedal(second);
  e.link = 'none';
  new Link(e, q.port).start();
  await sleep(1500);
  is('connected', e.link === 'connected');
  for (const key of ['bordun/0', 'sprawl/0']) {
    const b = e.banks[key];
    is(key, !b.presets[0] && !near(b.current.knobs[0], 0.77) && !near(b.playing.knobs[0], 0.77) && b.loaded.from === 'current');
  }
  await q.off();
  await Deno.remove(second).catch(() => {});
});
test('backup and restore', async (flash) => {
  const { p, e, l } = await on(flash);
  model.setKnob(e, 0, 0.42);
  l.knob(0, 0.42);
  model.save(e, 1);
  l.save(1);
  await sleep(300);
  const b = JSON.parse(JSON.stringify(l.backup()));
  is('complete', b.sounds.length === 54 && near(readSound(b.sounds[1]).sound.knobs[0], 0.42));
  model.setKnob(e, 0, 0.9);
  l.knob(0, 0.9);
  model.save(e, 1);
  l.save(1);
  model.useModule(e, 1, 'mnemonic');
  l.choose();
  await sleep(200);
  await l.restore(b);
  await sleep(1300);
  is('back', near(model.bank(e).presets[0]!.knobs[0], 0.42) && e.setup.modules[1] === 'sprawl' && !model.restartWaits(e));
  let refused = '';
  await l.restore({ ...b, setup: 'ff'.repeat(15) }).catch((x) => (refused = x.message));
  is('a damaged one changes nothing', refused.includes('refused') && near(model.bank(e).presets[0]!.knobs[0], 0.42));
  await p.off();
});
test('meter', async (flash) => {
  const { p, l } = await on(flash);
  const seen: (number | null)[] = [];
  l.onMeter = (v) => seen.push(v);
  l.meter(true);
  await sleep(300);
  is('silence', seen.length > 2 && seen.every((v) => v !== null && v < -40));
  p.write('!input 0.3\n');
  await sleep(700);
  is('playing', seen.some((v) => v !== null && v > 0));
  await p.off();
});
Deno.test("a sound survives the way through the pedal's format", () => {
  const s = { knobs: [0, 0.25, 0.5, 0.75, 1, 0.125], sw: [2, 1] as [number, number] }, r = readSound(writeSound(s));
  is('same', r.valid && r.sound.knobs.every((v, i) => v === s.knobs[i]) && r.sound.sw[0] === 2 && r.sound.sw[1] === 1);
});
test('commands that arrive together are done in order', async (flash) => {
  const { p, e } = await on(flash);
  const k = (i: number, v: number) => {
    const b = new Uint8Array(4);
    new DataView(b.buffer).setFloat32(0, v, true);
    return `k ${i} ${Array.from(b, (x) => x.toString(16).padStart(2, '0')).join('')}`;
  };
  p.write(
    [k(0, 0.31), 'save 1', k(0, 0.62), 'save 2', 'load 0', 'slot 1', k(0, 0.93), 'save 1', 'slot 0', 'load 1'].map((c, i) => `${100 + i} ${c}\n`)
      .join(''),
  );
  await sleep(1200);
  const at = (key: string, n: number) => e.banks[key].presets[n]!.knobs[0];
  is('each its own', near(at('bordun/0', 0), 0.31) && near(at('bordun/0', 1), 0.62) && near(at('sprawl/0', 0), 0.93));
  is('last one plays', e.slot === 0 && near(model.bank(e).playing.knobs[0], 0.31));
  await p.off();
});
