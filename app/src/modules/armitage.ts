// Armitage: pedals/nitrolab/modules/explorer.h (the SW3 MIDDLE instance), explorer_constants.h
import { cents, hz, num, percent, seconds, semitones } from '../lib/format.ts';
import { atNoon, exponential, step } from '../lib/knob.ts';
import { bySide, MIX, type Module, one, type Setting, steps, two, unused } from './types.ts';

export const armitage: Module = {
  id: 'armitage',
  name: 'Armitage',
  type: 'Polyphonic synth',
  about:
    'A polyphonic synth voice without pitch tracking. The input is split into 84 frequency bands, and each band drives its own oscillator. Chords and bends are followed without note detection.',
  revision: 1,
  colours: { body: '#2a4a73', ink: '#f4f3ee', knob: '#10213a', band: '#f4f3ee', bandText: '#2a4a73' },
  icon:
    '<rect x="4" y="26" width="5.6" height="14"/><rect x="12" y="16" width="5.6" height="34"/><rect x="20" y="7" width="5.6" height="52"/><rect x="28" y="3" width="5.6" height="60"/><rect x="36" y="12" width="5.6" height="42"/><rect x="44" y="2" width="5.6" height="62"/><rect x="52" y="8" width="5.6" height="50"/><rect x="60" y="18" width="5.6" height="30"/><rect x="68" y="25" width="5.6" height="16"/>',
  switches: [
    {
      name: 'Voice',
      positions: ['FM', 'Wavetable', 'Harm./Shift'],
      texts: [
        'FM voice.',
        'Wavetable voice with filter.',
        'Harmonics, frequency shift or interval, selected with Knob 1.',
      ],
    },
    {
      name: 'Octave',
      positions: ['+1 octave', 'As played', '−1 octave'],
      texts: [
        'One octave above the played note.',
        'At the played pitch.',
        'One octave below the played note.',
      ],
    },
  ],
  feet: [{}, { tap: 'Bypass' }],
  knobs: ({ sw: [a], x: k }) => {
    const ti = step(k[0], 11), m = step(k[0], 3);
    const touch = (t: string) =>
      two(
        'Touch',
        'pluck',
        'swell',
        `Each note opens ${t} and closes again, 0.3 s at the left end.`,
        'Slowest decay, 14 s.',
        `Each note opens ${t} slowly, up to 8 s at the right end.`,
      );
    return a === 0
      ? [
        steps('FM ratio', 11, 'ratio ' + RATIOS[ti], '0.5, 1, 1.41, 1.5, 1.73, 2, 2.5, 2.73, 3, 3.5, 4.'),
        one('Feedback', 'none → full', 'Feedback of the FM modulator.'),
        one('FM amount', 'sine → full', 'FM depth, limited per band so that it does not alias.'),
        touch('the FM amount'),
        two(
          'LFO',
          'triangle',
          'steps',
          'Triangle LFO on feedback and FM amount, faster towards the left.',
          'Off.',
          'Three-step LFO on feedback and FM amount, faster towards the right.',
        ),
        MIX,
      ]
      : a === 1
      ? [
        steps('Wavetable', 11, TABLES[ti], TABLES.join(', ') + '.'),
        ti < 2
          ? one('Resonance', 'low → high', 'Resonance of the filter. Saw and Pulse have a single wave.')
          : one('Timbre', 'wave position', ti === 10 ? 'Position in the wavetable, 16 steps.' : 'Position in the wavetable, continuous.'),
        one('Filter', '250 Hz → 16 k', 'Low-pass filter, 250 Hz to 16 kHz.'),
        touch('the filter, with most wavetables also the timbre,'),
        two(
          'LFO',
          'triangle',
          'steps',
          'Triangle LFO, faster towards the left. Targets depend on the wavetable.',
          'Off.',
          'Three-step LFO, faster towards the right. Targets depend on the wavetable.',
        ),
        MIX,
      ]
      : [
        steps('Model', 3, ['Harmonics', 'Freq. shift', 'Interval'][m], 'Harmonics, frequency shift, interval.'),
        [
          one('Harmonic', '1 → 6', 'Harmonic number, 1 to 6, crossfaded.'),
          two('Shift', '−800 Hz', '+800 Hz', 'Shifts down, up to 800 Hz.', 'No shift.', 'Shifts up, up to 800 Hz.'),
          two('Interval', '−12', '+12', 'Down to −12 semitones, stepped.', 'Unison.', 'Up to +12 semitones, stepped.', { steps: 25 }),
        ][m],
        [
          one('Fundamental', 'harm. → fund.', 'Crossfade from the harmonic to the fundamental.'),
          one('Tracking', 'equal → prop.', 'Same shift for every band, to a shift proportional to its frequency.'),
          two('Detune', '−50 ct', '+50 ct', 'Down to −50 cents.', 'No detuning.', 'Up to +50 cents.'),
        ][m],
        unused('Touch'),
        unused('LFO'),
        MIX,
      ];
  },
  value,
  start: [0.5, 0.4, 0.7, 0.35, 0.5, 0.6],
  examples: [
    { name: 'Glass bass', knobs: [0.3, 0.25, 0.6, 0.35, 0.5, 0.7], sw: [0, 1] },
    { name: 'Organ swell', knobs: [0.68, 0.4, 0.7, 0.8, 0.35, 0.8], sw: [1, 0] },
    { name: 'Metal crawl', knobs: [0.85, 0.6, 0.5, 0.2, 0.8, 0.75], sw: [1, 2] },
  ],
  detects: 'Note detection for Knob 4, pluck and swell.',
};

// ---- what a knob position means. Checked against the module code: test/values.test.ts
const RATIOS = ['0.5', '1', '1.41', '1.5', '1.73', '2', '2.5', '2.73', '3', '3.5', '4'];
const TABLES = ['Saw', 'Pulse', 'PWM', 'Sync', 'Vocal', 'Wood', 'Brass', 'Organ', 'PPG', 'Metal', 'Lo-fi'];
// fastest LFO per table: triangle side, steps side
const LFO_MAX = [[20, 20], [20, 20], [18, 14], [12, 20], [20, 20], [20, 20], [20, 20], [30, 30], [20, 20], [20, 20], [0.4552, 12]];
function value({ sw: [voice], x }: Setting, i: number): string {
  const v = x[i], t = 2 * v - 1, table = step(x[0], 11), model = step(x[0], 3);
  if (i === 0) return voice === 0 ? `ratio ${RATIOS[table]}` : voice === 1 ? TABLES[table] : ['harmonics', 'frequency shift', 'interval'][model];
  if (voice === 2) {
    if (i > 2) return '';
    if (i === 1) {
      if (model === 0) return `harmonic ${num(1 + 5 * v, 1)}`;
      if (model === 2) {
        const n = step(v, 25) - 12;
        return n ? semitones(n) : '';
      }
      const shift = 801 ** Math.abs(t) - 1;
      return bySide(v, () => `−${hz(shift)}`, () => `+${hz(shift)}`);
    }
    return model === 2 ? bySide(v, () => cents(50 * t), () => cents(50 * t)) : percent(v);
  }
  if (i === 3) {
    return t <= 0 || atNoon(v)
      ? `closes in ${seconds(exponential(14, 0.3, Math.max(0, -t)))}`
      : `opens in ${seconds(t <= 0.2 ? 0.1 : exponential(0.1, 8, (t - 0.2) / 0.8))}`;
  }
  if (i === 4) {
    const rate = (side: number) => hz(exponential(0.2, voice === 1 ? LFO_MAX[table][side] : 20, Math.abs(t)));
    return bySide(v, () => `triangle, ${rate(0)}`, () => `steps, ${rate(1)}`);
  }
  if (voice === 1 && i === 2) return hz(exponential(250, 16000, v));
  if (voice === 1 && table < 2) return `Q ${num(exponential(0.3, 3, v), 1)}`;
  if (voice === 1 && table === 10) return `wave ${Math.round(v * 15) + 1} of 16`;
  return percent(v);
}
