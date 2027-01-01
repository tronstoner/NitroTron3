// Schism: pedals/nitrotron3m/modules/schism.h, constants in pedals/nitrotron3/constants.h and pedals/nitrotron3m/constants.h
import { decibel, hz, num, percent } from '../lib/format.ts';
import { atNoon, exponential, step } from '../lib/knob.ts';
import { bySide, MIX, type Module, one, type Setting, steps, two } from './types.ts';
import { pulseWidth, voices } from './shared.ts';

export const schism: Module = {
  id: 'schism',
  name: 'Schism',
  type: 'Distortion / filter',
  about:
    'A signal divided, damaged, and rebuilt: drive first, then filter. SW1 selects what enters the filter, SW2 selects the filter. The range extends from controlled reinforcement to self-oscillation, clipping, sputter, and broken digital edges.',
  revision: 1,
  colours: { body: '#f1eee6', ink: '#c81f19', knob: '#161616', band: '#c81f19', bandText: '#fff' },
  icon: '<path d="M4 5h37L29 27l12 6-17 29H4z"/><path d="M51 2h25v57H36l15-28-11-7z"/>',
  switches: [
    {
      name: 'Drive type',
      positions: ['Cheby/Fold', 'PLL', 'Synth'],
      texts: [
        'Chebyshev waveshaper left, wavefolder right on Knob 4.',
        'PLL square wave, 13 types on Knob 4.',
        'Pitch-tracked oscillator, waveform on Knob 4.',
      ],
    },
    {
      name: 'Filter type',
      positions: ['Moog', 'Grendel', 'Phaser'],
      texts: [
        'Moog-style ladder low-pass filter.',
        'Grendel-style formant filter.',
        'Six-stage phaser.',
      ],
    },
  ],
  feet: [{}, { tap: 'Bypass' }],
  knobs: ({ sw: [a, b], x: k }) => {
    return [
      [
        one('Cutoff', '20 Hz → 8 k', 'Filter cutoff, 20 Hz to 8 kHz.'),
        one('Vowel', 'oo → ee', 'Vowel position, from closed “oo” to open “ee”.'),
        one('Centre', 'low → high', 'Centre frequency of the phaser.'),
      ][b],
      b === 2
        ? two(
          'Response',
          'notch',
          'peak',
          'Notches, the classic phaser. Second half of the travel: wider sweep.',
          'No filtering.',
          'Resonant peaks. Second half of the travel: wider sweep.',
        )
        : b === 0
        ? one('Resonance', 'to self-osc.', 'Resonance up to self-oscillation.')
        : one('Size', 'large → small', 'Mouth size: large and low to small and high.'),
      [
        two(
          'Envelope',
          'slow',
          'fast',
          'Playing opens the filter slowly.',
          'No movement.',
          'Playing opens the filter at once; further right it closes faster.',
        ),
        two('Envelope', 'to ee', 'to oo', 'Playing moves the vowel towards “ee”.', 'No movement.', 'Playing moves the vowel towards “oo”.'),
        two(
          'LFO',
          'triangle',
          'random',
          'Triangle LFO, faster towards the left.',
          'No movement.',
          'Random steps, faster towards the right. Each note starts a new step.',
        ),
      ][b],
      [
        two('Drive', 'cheby', 'fold', 'Chebyshev waveshaper: octave up, metallic harmonics.', 'Clean.', 'Sine wavefolder.'),
        steps(
          'PLL type',
          13,
          '13 types',
          'Preselected PLL settings inspired by the Ray Gun Youth: unstable tracking, octaves, fifths, higher multiples.',
        ),
        two('Synth', 'saws', 'pulse', 'Up to 7 detuned saws.', 'Single saw.', 'Pulse-width modulation, first deeper, then faster.'),
      ][a],
      two('Filter drive', '−12 dB', '× 8', 'Less level into the filter, down to −12 dB.', 'Unity.', 'More level into the filter, up to × 8.'),
      MIX,
    ];
  },
  value,
  start: [0.6, 0.3, 0.65, 0.7, 0.5, 0.6],
  examples: [
    { name: 'Talking bass', knobs: [0.4, 0.5, 0.8, 0.75, 0.6, 0.8], sw: [0, 1] },
    { name: 'Tracker on fire', knobs: [0.6, 0.4, 0.6, 0.55, 0.7, 0.75], sw: [1, 0] },
    { name: 'Slow swirl', knobs: [0.4, 0.2, 0.3, 0.5, 0.5, 0.6], sw: [0, 2] },
  ],
  detects: 'Envelope for filter and synth, input of the PLL, note detection for random steps.',
};

// ---- what a knob position means. Checked against the module code: test/values.test.ts
const VOWELS = ['oo', 'oh', 'ah', 'eh', 'ee'];
function value({ sw: [drive, filter], x }: Setting, i: number): string {
  const v = x[i], t = Math.abs(2 * v - 1); // t: distance from noon
  switch (i) {
    case 0: {
      if (filter !== 1) return hz(filter === 0 ? exponential(20, 8000, v) : exponential(100, 4000, v));
      const p = 4 * v, near = Math.round(p);
      return Math.abs(p - near) < 0.2 ? VOWELS[near] : `${VOWELS[Math.floor(p)]} to ${VOWELS[Math.ceil(p)]}`;
    }
    case 1:
      if (filter === 0) return percent(v);
      if (filter === 1) return `× ${num(0.5 + 1.1 * v, 2)}`;
      return bySide(v, () => `notch ${percent(Math.min(1, t / 0.5))}`, () => `peak ${percent(Math.min(1, t / 0.5))}`);
    case 2: {
      if (t < 0.05) return '';
      if (filter === 2) return bySide(v, () => `triangle, ${hz(exponential(0.02, 80, t))}`, () => `random, ${hz(exponential(0.01, 40, t))}`, false);
      if (filter === 1) return bySide(v, () => `towards ee, ${percent(t)}`, () => `towards oo, ${percent(t)}`, false);
      const depth = ((t - 0.05) / 0.95) ** 2;
      return bySide(v, () => `opens slowly, ${percent(depth)}`, () => `opens fast, ${percent(depth)}`, false);
    }
    case 3:
      if (drive === 0) return bySide(v, () => `cheby ${percent(t)}`, () => `folding ${percent(t)}`);
      if (drive === 1) return `type ${step(v, 13) + 1} of 13`;
      if (v >= 0.46 && (v < 0.5 || atNoon(v))) return '';
      return v < 0.5 ? `${voices((0.46 - v) / 0.46)} saws, ${num(10 + (25 * (0.46 - v)) / 0.46)} cents` : pulseWidth(t);
    default:
      return bySide(v, () => decibel(20 * Math.log10(0.25 + 1.5 * v)), () => decibel(20 * Math.log10(1 + 7 * t)));
  }
}
