// The rules in src/lib/model.ts.
import {
  bank,
  canSave,
  type Editor,
  load,
  nameOf,
  newEditor,
  overwrites,
  restartWaits,
  save,
  setKnob,
  setSwitch,
  useModule,
  waits,
} from '../src/lib/model.ts';
import { MODULE_IDS, MODULES, reading, setting } from '../src/modules/index.ts';
import { toPosition, toRaw } from '../src/lib/knob.ts';

const is = (what: string, ok: boolean) => {
  if (!ok) throw new Error(what);
};
const connected = (): Editor => ({ ...newEditor(), link: 'connected' });

Deno.test('current keeps every change', () => {
  const e = connected();
  setKnob(e, 0, 0.9);
  setSwitch(e, 1, 2);
  is('kept', bank(e).current.knobs[0] === 0.9 && bank(e).current.sw[1] === 2 && !bank(e).changed);
});
Deno.test('a loaded preset changes only until something else is loaded', () => {
  const e = connected();
  setKnob(e, 0, 0.2);
  save(e, 1);
  setKnob(e, 0, 0.7);
  is('marked', bank(e).changed && bank(e).presets[0]!.knobs[0] === 0.2 && bank(e).current.knobs[0] === 0.2);
  is('asks', overwrites(e, 1) && !overwrites(e, 2));
  load(e, { from: 'current' });
  load(e, { from: 'preset', n: 1 });
  is('dropped', bank(e).playing.knobs[0] === 0.2);
  load(e, { from: 'preset', n: 2 });
  is('empty preset: nothing happens', bank(e).loaded.from === 'preset' && (bank(e).loaded as { n: number }).n === 1);
});
Deno.test('an example overwrites nothing until it is saved, and is itself never changed', () => {
  const e = connected(), before = JSON.stringify([bank(e).current, bank(e).presets]), example = JSON.stringify(MODULES.bordun.examples[2]);
  load(e, { from: 'example', n: 2 });
  setKnob(e, 0, 0.1);
  setSwitch(e, 0, 0);
  is(
    'untouched',
    JSON.stringify([bank(e).current, bank(e).presets]) === before && bank(e).changed && JSON.stringify(MODULES.bordun.examples[2]) === example,
  );
  save(e, 2);
  is('saved', bank(e).presets[1]!.knobs[0] === 0.1 && !bank(e).changed);
});
Deno.test('modules wait for a restart and keep their sounds', () => {
  const e = connected();
  e.slot = 1;
  setKnob(e, 0, 0.11);
  save(e, 1);
  useModule(e, 1, 'vestige');
  is('waits', waits(e, 1) && restartWaits(e) && !canSave(e) && e.running.modules[1] === 'sprawl');
  useModule(e, 1, 'sprawl');
  is('back', !restartWaits(e) && bank(e).presets[0]!.knobs[0] === 0.11);
});
Deno.test('the same module twice: own sounds', () => {
  const e = connected();
  useModule(e, 0, 'sprawl');
  useModule(e, 1, 'sprawl');
  e.slot = 0;
  setKnob(e, 0, 0.3);
  e.slot = 1;
  setKnob(e, 0, 0.8);
  is(
    'separate',
    bank(e, 0).current.knobs[0] === 0.3 && bank(e, 1).current.knobs[0] === 0.8 && nameOf(e, 0) === 'Sprawl 2' && nameOf(e, 1) === 'Sprawl',
  );
});
Deno.test('without a pedal nothing can be saved and nothing waits', () => {
  const e = newEditor();
  useModule(e, 0, 'vestige');
  save(e, 1);
  is('explore', !waits(e, 0) && bank(e, 0).presets[0] === null);
});
Deno.test('knob positions: both stops and noon are reachable', () => {
  is('ends', toRaw(0) === 0 && toRaw(0.5) === 0.5 && Math.abs(toRaw(1) - 0.964) < 1e-9 && toPosition(0.968) === 1);
  for (let p = 0; p <= 1; p += 0.01) is(`round trip ${p}`, Math.abs(toPosition(toRaw(p)) - p) < 1e-9);
});
Deno.test('every control has a name, a value and a text in every switch position', () => {
  for (const id of MODULE_IDS) {
    for (let a = 0; a < 3; a++) {
      for (let b = 0; b < 3; b++) {
        for (let k = 0; k <= 20; k++) {
          const s = setting([a, b], Array(6).fill(k / 20), 'guitar'), knobs = MODULES[id].knobs(s);
          is(`${id} ${a}${b}: six knobs`, knobs.length === 6);
          knobs.forEach((n, i) => {
            const all = [n.name, reading(MODULES[id], s, i, n), ...Object.values(n).filter((v) => typeof v === 'string')];
            const empty = n.type === 'two' && n.time ? all.slice(0, 2) : all;
            is(
              `${id} ${a}${b} knob ${i + 1} at ${k / 20}: ${JSON.stringify(n)}`,
              empty.every((t) => t && !/undefined|NaN|Infinity/.test(t as string)),
            );
          });
        }
      }
    }
  }
  for (const id of MODULE_IDS) {
    for (const x of MODULES[id].examples) {
      is(
        `${id} ${x.name}`,
        x.knobs.length === 6 && [...x.knobs, ...x.sw.map((v) => v / 2)].every((v) => v >= 0 && v <= 1),
      );
    }
  }
});
Deno.test('a module moved in two steps keeps its sounds, a second one above does not take them', () => {
  const e = connected();
  e.slot = 1;
  setKnob(e, 0, 0.33);
  useModule(e, 0, 'sprawl');
  is('stays', bank(e, 1).current.knobs[0] === 0.33 && bank(e, 0).current.knobs[0] !== 0.33);
  useModule(e, 1, 'vestige');
  is('moved', bank(e, 0).current.knobs[0] === 0.33 && nameOf(e, 0) === 'Sprawl');
});
