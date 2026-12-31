import { armitage } from './armitage.ts';
import { bordun } from './bordun.ts';
import { mnemonic } from './mnemonic.ts';
import { schism } from './schism.ts';
import { sprawl } from './sprawl.ts';
import { vestige } from './vestige.ts';
import { atNoon, remap } from '../lib/knob.ts';
import { capital, num } from '../lib/format.ts';
import type { Instrument, Knob, Module, ModuleId, Setting } from './types.ts';

export const MODULES: Record<ModuleId, Module> = { bordun, sprawl, schism, armitage, mnemonic, vestige };
export const MODULE_IDS = Object.keys(MODULES) as ModuleId[];

export const setting = (sw: [number, number], raw: number[], instrument: Instrument): Setting => ({ sw, raw, instrument, x: raw.map(remap) });

/** The value line of a knob: its own setting only, never a clock position or a combination of knobs. */
export function reading(m: Module, s: Setting, i: number, k: Knob = m.knobs(s)[i]): string {
  if (k.type === 'unused') return 'No function';
  if (i === 5) return `${num(atNoon(s.x[5]) ? 50 : s.x[5] * 100)} % effect`;
  const v = m.value(s, i);
  if (v) return capital(v);
  return k.type === 'two' ? (k.noon ?? k.noonText.replace(/\.$/, '').split(',')[0]) : '';
}
/** Which side of a two-sided knob is active: -1, 0 = noon, 1. */
export function side(m: Module, s: Setting, i: number, k: Knob = m.knobs(s)[i]): number {
  if (k.type !== 'two') return 0;
  const v = s.x[i];
  if (k.time) return Math.abs(v - 0.5) <= 0.06 ? 0 : Math.sign(v - 0.5);
  // Touch (Armitage) and stepped intervals have a value at noon, too
  if (m.value(s, i) === '' || atNoon(v)) return 0;
  return v < 0.5 ? -1 : 1;
}
