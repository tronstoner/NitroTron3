// The value texts of the editor against what the real module code does (facts.json, written by
// tools/app-facts.sh from the firmware's modules).
import facts from './facts.json' with { type: 'json' };
import { MODULES, reading, setting } from '../src/modules/index.ts';
import * as f from '../src/lib/format.ts';
import type { ModuleId } from '../src/modules/types.ts';

const signedHz = (v: number) => (Math.abs(v) < 0.05 ? 'No shift' : (v < 0 ? '−' : '+') + f.hz(Math.abs(v)));
const DIVISION: [number, string][] = [
  [1 / 4, '1/4'],
  [1 / 3, '1/3'],
  [1 / 2, '1/2'],
  [2 / 3, '2/3'],
  [3 / 4, '3/4'],
  [1, '1/1'],
  [4 / 3, '4/3'],
  [3 / 2, '3/2'],
  [2, '2/1'],
  [3, '3/1'],
  [4, '4/1'],
];
const TABLES = ['Saw', 'Pulse', 'PWM', 'Sync', 'Vocal', 'Wood', 'Brass', 'Organ', 'PPG', 'Metal', 'Lo-fi'];

// fact -> the text the editor has to show. A leading ~ = the text only has to contain it.
const TEXT: Record<string, (v: number, m: string, sw: number[]) => string> = {
  semi: (v, m, sw) => (m.startsWith('bordun') && sw[1] === 0 ? f.noteFromA(v) : f.semitones(v)),
  octave: (v) => `octave ${f.signed(v).replace('+', '')}`,
  octaves_added: (v) => (v ? `${f.signed(v)} octave${Math.abs(v) === 1 ? '' : 's'}` : 'as played'),
  cents: f.cents,
  lowpass_hz: (v) => `low-pass, ${f.hz(v)}`,
  highpass_hz: (v) => `high-pass, ${f.hz(v)}`,
  fold: (v) => `folding ${f.percent(v)}`,
  fm: (v) => `FM ${f.percent(v)}`,
  voices: (v) => `~${v} voices`,
  saws: (v) => `~${v} saws`,
  detune: (v) => `~, ${f.num(v)} cents`,
  chord: (v) => f.count(v, 'chord voice'),
  pwm_depth: (v) => `PWM, depth ${f.percent(v)}`,
  pwm_hz: (v) => `PWM, ${f.hz(v)}`,
  hz: f.hz,
  size: (v) => `× ${f.num(v, 2)}`,
  env_slow: (v) => `opens slowly, ${f.percent(v)}`,
  env_fast: (v) => `opens fast, ${f.percent(v)}`,
  notch: (v) => `notch ${f.percent(v)}`,
  peak: (v) => `peak ${f.percent(v)}`,
  tri_hz: (v) => `triangle, ${f.hz(v)}`,
  random_hz: (v) => `random, ${f.hz(v)}`,
  steps_hz: (v) => `steps, ${f.hz(v)}`,
  pll: (v, m) => `type ${v} of ${m === 'schism' ? 13 : 15}`,
  gain: (v) => f.decibel(20 * Math.log10(v)),
  around: (v) => `around ${f.semitones(v)}`,
  shift_hz: signedHz,
  live: () => 'live',
  echo_rev_ms: (v) => `echo ${f.time(v)}, reverse`,
  echo_fwd_ms: (v) => `echo ${f.time(v)}, forward`,
  smear: (v) => `smear ${f.percent(v)}`,
  glitch: (v) => `glitch ${f.percent(v)}`,
  crush_hz: (v) => `crush to ${f.hz(v)}`,
  trem_hz: (v) => `tremolo, ${f.hz(v)}`,
  ring: (v) => `ring mod, × ${f.num(v, 1)}`,
  reverb: (v) => `reverb ${f.percent(v)}`,
  feedback: (v) => `~feedback ${f.percent(v)}`,
  ratio: (v) => `ratio ${Math.round(v * 100) / 100}`,
  table: (v) => TABLES[v],
  model: (v) => ['harmonics', 'frequency shift', 'interval'][v],
  closes_s: (v) => `closes in ${f.seconds(v)}`,
  opens_s: (v) => `opens in ${f.seconds(v)}`,
  q: (v) => `Q ${f.num(v, 1)}`,
  harmonic: (v) => `harmonic ${f.num(v, 1)}`,
  division: (v) => DIVISION.find(([d]) => Math.abs(d - v) < 0.01)![1] + ' beat',
  phaser_hz: (v) => `phaser, ${f.hz(v)}`,
  flanger_hz: (v) => `flanger, ${f.hz(v)}`,
  half: (v) => `${f.percent(v)} half speed`,
  double: (v) => `${f.percent(v)} double speed`,
  free: () => '~free',
  time_ms: f.time,
  time_rev_ms: (v) => `${f.time(v)}, reverse`,
  time_fwd_ms: (v) => `${f.time(v)}, forward`,
  timeline: (v) => `timelines ${f.percent(v)}`,
  odd: (v) => `odd cycles ${f.percent(v)}`,
  degrade: (v) => `degrade ${f.percent(v)}`,
  errors: (v) => `glitch ${f.percent(v)}`,
  pulses: (v) => `${f.count(v, 'pulse')} per time`,
  hits: (v) => `~${v} hits`,
  of: (v) => `~hits in ${v}`,
  repeats: (v) => f.count(v, 'repeat'),
  sustain_s: (v) => `sustain ${f.seconds(v)}`,
  fade_s: (v) => `fade ${f.seconds(v)}`,
};

Deno.test('value texts = what the modules do', () => {
  const wrong: string[] = [];
  let compared = 0;
  for (const [mod, a, b, i, raw, k1, name, v] of facts as [string, number, number, number, number, number, string, number][]) {
    const guitar = mod.endsWith('-guitar'), id = mod.replace('-guitar', '') as ModuleId;
    const knobs = [k1, 0.5, 0.5, 0.5, 0.5, 0.5];
    knobs[i] = raw;
    const s = setting([a, b], knobs, guitar ? 'guitar' : 'bass'), knob = MODULES[id].knobs(s)[i];
    const shown = reading(MODULES[id], s, i, knob).toLowerCase();
    // At noon the editor says the noon word (Open, Clean, A ...) although a knob is never exactly there.
    if (
      raw === 0.5 && knob.type === 'two' &&
      shown === reading(MODULES[id], setting([a, b], knobs.map((k, j) => (j === i ? 0.485 : k)), guitar ? 'guitar' : 'bass'), i).toLowerCase()
    ) continue;
    compared++;
    // rounding may fall either way
    const ok = [v, v * 1.001, v * 0.999].some((w) => {
      const t = TEXT[name](Number.isInteger(v) ? v : w, id, [a, b]).toLowerCase();
      return t.startsWith('~') ? shown.includes(t.slice(1)) : shown === t || (t === 'unison' && shown === 'around unison');
    });
    // Mnemonic keeps a division a little beyond its border (MNEM_DIV_HYST): what it shows depends on where the knob came from.
    const sticks = name === 'division' && [-0.016, 0.016].some((d) => {
      const s2 = setting([a, b], knobs.map((k, j) => (j === i ? k + d : k)), 'bass');
      return reading(MODULES[id], s2, i).toLowerCase() === TEXT[name](v, id, [a, b]);
    });
    if (!ok && !sticks) wrong.push(`${mod} SW ${a}${b} knob ${i + 1} at ${raw} (K1 ${k1}): shows "${shown}", module: ${TEXT[name](v, id, [a, b])}`);
  }
  console.log(`${compared} of ${facts.length} positions compared`);
  if (wrong.length) throw new Error(`${wrong.length} wrong:\n` + wrong.slice(0, 40).join('\n'));
});
