// Mnemonic: pedals/chronotron3/modules/mnemonic.h (Controls), mnemonic_constants.h
import { hz, percent } from '../lib/format.ts';
import { exponential, fromNoon, step } from '../lib/knob.ts';
import { bySide, colour, MIX, type Module, type Setting, steps, two } from './types.ts';

export const mnemonic: Module = {
  id: 'mnemonic',
  name: 'Mnemonic',
  type: 'Tap-tempo delay',
  about:
    'A tap-tempo tape and bucket-brigade delay. When the delay time changes, the pitch of the repeats bends with it. Tone, colour and tape saturation sit inside the feedback loop, so every repeat is processed again.',
  revision: 1,
  colours: { body: '#24502f', ink: '#a9d534', knob: '#0d2113', band: '#a9d534', bandText: '#12301a' },
  icon:
    '<path fill-rule="evenodd" d="M2 8h76v48H2zM22 20a12 12 0 1 0 .01 0zM58 20a12 12 0 1 0 .01 0zM30 46h20v5H30z"/><path d="M22 27a5 5 0 1 0 .01 0zM58 27a5 5 0 1 0 .01 0z"/>',
  switches: [
    {
      name: 'FS1 hold',
      positions: ['Spin up', 'Loop', 'Freeze'],
      texts: [
        'Spin up: while FS1 is held, delay time falls and feedback rises. Release to return.',
        'Loop: hold FS1 to record up to 16 s, release to play the loop into the delay.',
        'Freeze: hold FS1, release to sustain the last 0.4 s. FS2 hold clears it.',
      ],
    },
    {
      name: 'Mode',
      positions: ['Delay', 'Two delays', 'PLL'],
      texts: [
        'One delay line.',
        'Second, narrow-band delay line with its own rhythm.',
        'The input is converted to a PLL square wave before the delay.',
      ],
    },
  ],
  feet: [{ tap: 'Tap tempo', hold: 'switch 1' }, { tap: 'Bypass', hold: 'Clear all' }],
  knobs: ({ sw: [a, b], x: k }) => {
    return [
      two('Tone', 'dark', 'thin', 'Low-pass: repeats get darker.', 'Full range.', 'High-pass: repeats get thinner.'),
      two(
        'Division',
        '1/4',
        '4/1',
        'Shorter than the tapped beat: 3/4, 2/3, 1/2, 1/3, 1/4.',
        '1/1, the tapped beat.',
        'Longer than the tapped beat: 4/3, 3/2, 2/1, 3/1, 4/1.',
        { steps: 11, noon: '1/1 beat' },
      ),
      [
        two(
          'Modulation',
          'phaser',
          'flanger',
          'Phaser before dry and delay signal, faster towards the left.',
          'Off.',
          'Flanger before dry and delay signal, faster towards the right.',
        ),
        two(
          'Shift',
          'down',
          'up',
          'Shifts the second line down, 13 semitone steps, E2 to E3.',
          'No shift.',
          'Shifts the second line up, 13 semitone steps, E3 to E4.',
          { steps: 27 },
        ),
        steps(
          'PLL type',
          15,
          '15 types',
          'Fifteen PLL settings: unstable tracking, octaves, fifths, higher multiples. The outer two on each side add tremolo.',
        ),
      ][b],
      colour(),
      two('Reverb / feedback', 'reverb', 'feedbk', 'More reverb, with decaying repeats.', 'Single repeat.', 'More feedback, up to self-oscillation.'),
      MIX,
    ];
  },
  value,
  start: [0.5, 0.5, 0.5, 0.6, 0.65, 0.45],
  examples: [
    { name: 'Worn slapback', knobs: [0.45, 0.3, 0.5, 0.7, 0.6, 0.4], sw: [0, 0] },
    { name: 'Two broken clocks', knobs: [0.4, 0.6, 0.6, 0.3, 0.68, 0.5], sw: [1, 1] },
    { name: 'Endless', knobs: [0.5, 0.7, 0.5, 0.8, 0.95, 0.55], sw: [2, 0] },
  ],
  detects: 'Input of the PLL, Switch 2 DOWN.',
};

// ---- what a knob position means. Checked against the module code: test/values.test.ts
const DIVISIONS = ['1/4', '1/3', '1/2', '2/3', '3/4', '1/1', '4/3', '3/2', '2/1', '3/1', '4/1'];
function value({ sw: [, mode], x, raw }: Setting, i: number): string {
  const v = x[i];
  switch (i) {
    case 0: { // two band edges that also move towards each other
      const t = (2 * v - 1) * 0.65, bend = Math.abs(t) ** 1.6, narrow = 1 - 0.5 * Math.abs(t);
      const low = t > 0 ? exponential(20, 4000, bend) : 20, high = t < 0 ? exponential(20000, 180, bend) : 20000, centre = Math.sqrt(low * high);
      return bySide(v, () => `low-pass, ${hz(exponential(centre, high, narrow))}`, () => `high-pass, ${hz(exponential(centre, low, narrow))}`);
    }
    case 1: {
      const d = step(v, 11);
      return d === 5 ? '' : `${DIVISIONS[d]} beat`;
    }
    case 2: {
      if (mode === 2) return `type ${step(v, 15) + 1} of 15`;
      const r = raw[2]; // both use the uncorrected position
      if (mode === 1) {
        const t = fromNoon(r, 0.01);
        if (t === 0) return '';
        const f = 82.41 * 2 ** ((Math.ceil(t * 13) - 1) / 12);
        return r < 0.5 ? `−${hz(f)}` : `+${hz(2 * f)}`;
      }
      const t = fromNoon(r, 0.06), base = exponential(0.1, 20, Math.min(t, 0.85));
      const rate = hz(t > 0.85 ? exponential(base, 200, (t - 0.85) / 0.15) : base);
      return bySide(r, () => `phaser, ${rate}`, () => `flanger, ${rate}`, t === 0);
    }
    case 3:
      return bySide(v, () => `BBD ${percent(1 - 2 * v)}`, () => `tape ${percent(2 * v - 1)}`);
    default: {
      const t = fromNoon(v, 0.05), gain = 1.3 * t;
      return bySide(v, () => `reverb ${percent(t)}`, () => `feedback ${percent(gain)}${gain > 1 ? ', self-oscillating' : ''}`, t === 0);
    }
  }
}
