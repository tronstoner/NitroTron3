// Bordun: pedals/nitrotron3m/modules/bordun.h, constants in pedals/nitrotron3/constants.h
import { cents, count, hz, noteFromA, num, percent, semitones, signed } from '../lib/format.ts';
import { exponential, fromNoon, step } from '../lib/knob.ts';
import { bySide, MIX, type Module, type Setting, steps, two } from './types.ts';
import { pulseWidth, voices } from './shared.ts';

export const bordun: Module = {
  id: 'bordun',
  name: 'Bordun',
  type: 'Oscillator / drone',
  about:
    'A second voice bound to the instrument. Bordun places an envelope-gated oscillator beside the dry signal. It can follow the played pitch, lock notes into a chosen octave, or hold a drone while the instrument moves around it.',
  revision: 1,
  colours: { body: '#1d1c1a', ink: '#efc11d', knob: '#0c0c0b', band: '#efc11d', bandText: '#1d1c1a' },
  icon: '<path d="M12 50V22l8-8 8 8v28zM32 50V8l8-7 8 7v42zM52 50V28l8-8 8 8v22zM4 55h72v8H4z"/>',
  switches: [
    {
      name: 'Waveform',
      positions: ['Saw', 'Triangle', 'Square'],
      texts: [
        '',
        '',
        '',
      ],
    },
    {
      name: 'Pitch mode',
      positions: ['Fixed', 'Octave-lock', 'Direct'],
      texts: [
        'Fixed: Knob 1 selects the note, Knob 2 the octave.',
        'Octave-locked: the played note, placed in the octave selected by Knob 2.',
        'Direct: the oscillator follows the played pitch, including bends.',
      ],
    },
  ],
  feet: [{}, { tap: 'Bypass' }],
  knobs: ({ sw: [a, b], x: k }) => {
    return [
      b
        ? two('Interval', '−12', '+12', 'Down to −12 semitones, stepped.', 'Unison.', 'Up to +12 semitones, stepped.', { steps: 25 })
        : two('Note', '−12', '+12', 'Lower notes, down to −12 semitones, stepped.', 'A.', 'Higher notes, up to +12 semitones, stepped.', {
          steps: 25,
        }),
      steps(
        'Octave',
        7,
        '7 octaves',
        ['Octave of the drone note.', 'Octave into which the played note is placed.', 'Octaves added to the played note.'][b],
      ),
      two('Fine tune', '−50 ct', '+50 ct', 'Down to −50 cents.', 'No detuning.', 'Up to +50 cents.'),
      a === 1 ? two('Filter / fold', 'LP', 'fold', 'Low-pass filter closes.', 'Open.', 'Wavefolding increases.') : two(
        'Filter',
        'LP',
        'HP',
        'Low-pass filter closes from 8 kHz to 250 Hz, with more saturation.',
        'Open.',
        'High-pass filter rises from 20 Hz to 2 kHz.',
      ),
      two(
        'Voice',
        ['unison', 'chord', 'PWM'][a],
        'FM',
        [
          'Detuned unison, up to 7 voices.',
          'Just-intonation chord, voices enter one by one.',
          'Pulse-width modulation, first deeper, then faster.',
        ][a],
        'One oscillator.',
        'Through-zero FM from the instrument. Depth follows knob and input level.',
      ),
      MIX,
    ];
  },
  value,
  start: [0.5, 0.5, 0.5, 0.35, 0.5, 0.5],
  examples: [
    { name: 'Sub drone in A', knobs: [0.5, 0.3, 0.5, 0.4, 0.5, 0.5], sw: [0, 0] },
    { name: 'Follow me, detuned', knobs: [0.5, 0.42, 0.54, 0.45, 0.2, 0.55], sw: [0, 2] },
    { name: 'FM wreck', knobs: [0.7, 0.5, 0.5, 0.75, 0.92, 0.7], sw: [1, 1] },
  ],
  detects: 'Envelope that opens the oscillator.',
};

// ---- what a knob position means. Checked against the module code: test/values.test.ts
function value({ sw: [wave, pitch], x, instrument }: Setting, i: number): string {
  const v = x[i];
  switch (i) {
    case 0: { // +-12 steps, noon 0.46..0.54
      const semi = v < 0.46 ? step(v / 0.46, 12) - 12 : v > 0.54 ? step((v - 0.54) / 0.46, 12) + 1 : 0;
      return semi === 0 ? '' : pitch ? semitones(semi) : noteFromA(semi);
    }
    case 1: {
      const octave = step(v, 7) - (instrument === 'guitar' ? 1 : 0);
      if (pitch < 2) return `octave ${signed(octave).replace('+', '')}`;
      const added = octave - 1;
      return added ? `${signed(added)} octave${Math.abs(added) === 1 ? '' : 's'}` : 'as played';
    }
    case 2:
      return bySide(v, () => cents(100 * v - 50), () => cents(100 * v - 50));
    case 3:
      return wave === 1
        ? bySide(v, () => `low-pass, ${hz(exponential(80, 8000, 2 * v))}`, () => `folding ${percent(2 * v - 1)}`)
        : bySide(v, () => `low-pass, ${hz(exponential(250, 8000, 2 * v))}`, () => `high-pass, ${hz(exponential(20, 2000, 2 * v - 1))}`);
    default: {
      const t = fromNoon(v, 0.04);
      if (t === 0) return '';
      if (v > 0.5) return `FM ${percent(t ** 3)}`;
      return wave === 0
        ? `${voices(t)} voices, ${num(6 + 16 * t)} cents`
        : wave === 1
        ? count(1 + Math.min(6, Math.floor(t * 7)), 'chord voice')
        : pulseWidth(t);
    }
  }
}
