// Sprawl: pedals/chronotron3/modules/sprawl.h (DeriveParams), sprawl_harmony.h, sprawl_constants.h
import { hz, num, percent, semitones, time } from '../lib/format.ts';
import { fromNoon, step } from '../lib/knob.ts';
import { bySide, colour, MIX, type Module, one, type Setting, two } from './types.ts';

export const sprawl: Module = {
  id: 'sprawl',
  name: 'Sprawl',
  type: 'Granular delay',
  about:
    'A granular delay and texture system. An 8-second rolling buffer is cut into grains that can drift, reverse, scatter, repeat, stretch, and lose their original pitch. Feedback turns fragments into clouds; frequency shifting inside the loop makes each return less related to the source.',
  revision: 1,
  colours: { body: '#b9bdbc', ink: '#161616', knob: '#161616', pointer: '#45c8d8', band: '#161616', bandText: '#45c8d8' },
  icon:
    '<path d="M5 24l17-9 11 13-9 15-18-4zM33 9l11-5 7 9-8 8-9-3zM36 34l11-5 8 9-7 10-12-3zM26 52l9-3 5 8-7 6-7-4zM57 16l8-3 4 7-6 5-6-4zM60 34l7-2 3 6-5 5-5-3zM50 54l7-2 3 6-6 4-4-3zM72 6l4-1 1 5-4 1zM74 27l4 0 0 4-4 0zM69 52l5-1 1 5-5 1z"/>',
  switches: [
    {
      name: 'Texture type',
      positions: ['Crush/Fold', 'BBD/Tape', 'Ring mod'],
      texts: [
        'Decimator left, wavefolder right on Knob 4.',
        'Bucket-brigade left, tape right on Knob 4.',
        'Tremolo and ring modulation on Knob 4.',
      ],
    },
    {
      name: 'Harmony type',
      positions: ['Interval', 'Cloud', 'Shift'],
      texts: [
        'Interval: all grains play at one fixed interval.',
        'Cloud: grains spread over neighbouring harmonic intervals.',
        'Shift: frequency shifter inside the feedback loop. Grains stay at unison.',
      ],
    },
  ],
  feet: [{ tap: 'Tap tempo', hold: 'Freeze buffer' }, { tap: 'Bypass', hold: 'Clear all' }],
  knobs: ({ sw: [a, b], x: k }) => {
    return [
      [
        two('Interval', '−12', '+12', 'Down to −12 semitones, stepped.', 'Unison.', 'Up to +12 semitones, stepped.', { steps: 25 }),
        two('Interval', '−1 oct', '+3 oct', 'Down to one octave below.', 'Around unison.', 'Up to three octaves above.'),
        two('Shift', 'down', 'up', 'Shifts down, up to about 1 kHz.', 'No shift.', 'Shifts up, up to about 1 kHz.'),
      ][b],
      two(
        'Buffer',
        'reverse',
        'forward',
        'Reverse playback. Longer echo towards the left, up to 1 s. Tap tempo reaches 7 s.',
        'Live, no delay.',
        'Forward playback. Longer echo towards the right, up to 1 s. Tap tempo reaches 7 s.',
      ),
      two(
        'Character',
        'smear',
        'glitch',
        'More diffusion, the grains smear into each other.',
        'Even stream of grains.',
        'Varying grain lengths, scatter, random reverse, bursts on the attack.',
      ),
      [
        two('Texture', 'crush', 'fold', 'Sample-rate reduction.', 'Clean.', 'Wavefolding.'),
        colour(),
        one('Texture', 'trem → ring', 'Lower third: tremolo, 1 to 15 Hz. Above: pitch-tracked ring modulation.'),
      ][a],
      two('Reverb / feedback', 'reverb', 'feedbk', 'More reverb.', 'Both off.', 'More feedback into the buffer, up to sustained drones.'),
      MIX,
    ];
  },
  value,
  start: [0.5, 0.75, 0.5, 0.5, 0.5, 0.5],
  examples: [
    { name: 'Slow cloud', knobs: [0.5, 0.85, 0.15, 0.5, 0.3, 0.6], sw: [1, 1] },
    { name: 'Broken echo', knobs: [0.5, 0.62, 0.8, 0.3, 0.72, 0.5], sw: [0, 0] },
    { name: 'Falling forever', knobs: [0.35, 0.7, 0.5, 0.6, 0.85, 0.55], sw: [1, 2] },
  ],
  detects: 'Attack detection for the bursts on Knob 3, right side.',
};

// ---- what a knob position means. Checked against the module code: test/values.test.ts
const INTERVALS = [-12, -7, -5, 0, 5, 7, 12, 19, 24, 28, 31, 36];
const RING = [1.5, 2.76, 3.5, 4.2, 5.4, 6.5, 7.3];
// C rounds halves away from zero
const round = (v: number) => Math.sign(v) * Math.round(Math.abs(v));
function value({ sw: [texture, harmony], x }: Setting, i: number): string {
  const v = x[i];
  switch (i) {
    case 0: {
      if (harmony === 0) {
        const n = round((v - 0.5) * 24);
        return n ? semitones(n) : '';
      }
      if (harmony === 1) {
        const n = round((v - 0.5) * (v < 0.5 ? 24 : 72));
        return `around ${semitones(INTERVALS.reduce((best, s) => (Math.abs(s - n) < Math.abs(best - n) ? s : best)))}`;
      }
      const t = fromNoon(v, 0.01); // exponential up to 1 kHz
      const shift = (1000 * (Math.exp(6 * t) - 1)) / (Math.exp(6) - 1);
      return bySide(v, () => `−${hz(shift)}`, () => `+${hz(shift)}`, shift < 0.05);
    }
    case 1: {
      const t = fromNoon(v, 0.06), echo = time((100 + 7900 * t) / 8);
      return bySide(v, () => `echo ${echo}, reverse`, () => `echo ${echo}, forward`, t === 0);
    }
    case 2: {
      const t = fromNoon(v, 0.06);
      return bySide(v, () => `smear ${percent(t)}`, () => `glitch ${percent(t)}`, t === 0);
    }
    case 3: {
      if (texture === 2) return v < 0.3 ? `tremolo, ${hz(1 + (v / 0.3) * 14)}` : `ring mod, × ${num(RING[step((v - 0.3) / 0.7, 7)], 1)}`;
      if (texture === 0) return bySide(v, () => `crush to ${hz(48000 / (1 + (1 - 2 * v) * 47))}`, () => `folding ${percent(2 * v - 1)}`);
      return bySide(v, () => `BBD ${percent(1 - 2 * v)}`, () => `tape ${percent(2 * v - 1)}`);
    }
    default: {
      const t = fromNoon(v, 0.05);
      return bySide(v, () => `reverb ${percent(t)}`, () => `feedback ${percent(t)}`, t === 0);
    }
  }
}
