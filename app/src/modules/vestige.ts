// Vestige: pedals/chronotron3/modules/vestige.h (Controls), vestige_constants.h; Time: vestige-time.ts
import { count, percent, seconds, time } from '../lib/format.ts';
import { exponential, fromNoon, remap, step } from '../lib/knob.ts';
import { isFree, periodMs } from './vestige-time.ts';
import { bySide, colour, MIX, type Module, type Setting, two } from './types.ts';

export const vestige: Module = {
  id: 'vestige',
  name: 'Vestige',
  type: 'Polymetric rhythm looper',
  about:
    'An automatic polymetric rhythm looper. It records each phrase as it is played and repeats it as one loop, two loops or a frozen sound. Knob 3 sets the rhythm: traditional timelines or odd cycles. Switch 2 selects errors or a shutter instead.',
  revision: 1,
  colours: { body: '#e8428a', ink: '#161616', knob: '#161616', pointer: '#ff5d9e', band: '#161616', bandText: '#ff4d94' },
  icon: '<path d="M14 4h26v6H20v48h20v6H14zM46 8h4v52h-4zM55 14h3v42h-3zM63 22h2.4v28H63zM70 29h1.8v14H70z"/><path d="M24 16h12v36H24z"/>',
  switches: [
    {
      name: 'Loops',
      positions: ['One loop', 'Two loops', 'Freeze'],
      texts: [
        'One loop. A new phrase replaces it.',
        'Two loops at a time.',
        'Freeze: sustains a 0.4 s fragment.',
      ],
    },
    {
      name: 'Knob 3 mode',
      positions: ['Rhythm', 'Random', 'Shutter'],
      texts: [
        'Rhythm: repeated and silent steps in fixed patterns.',
        'Random: wear and playback errors.',
        'Shutter: opens and closes the loops in time.',
      ],
    },
  ],
  feet: [{ tap: 'Tap tempo (3 taps)' }, { tap: 'On / off', hold: 'Keep loops' }],
  knobs: ({ sw: [a, b], x: k }) => {
    return [
      two('Speed', 'half', 'double', 'Crossfades to half speed.', 'Normal speed.', 'Crossfades to double speed.'),
      two('Time', 'reverse', 'forward', '', '', '', { time: a === 2 ? 'freeze' : 'loop' }),
      [
        two(
          'Rhythm',
          'timeline',
          'odd',
          'Patterns from traditional timelines, denser towards the left.',
          'Off.',
          'Euclidean patterns in odd cycles, denser towards the right.',
        ),
        two(
          'Errors',
          'degrade',
          'glitch',
          'The loop wears out with each pass.',
          'Off.',
          'Timing, level and playback errors, more towards the right.',
        ),
        two('Shutter', 'straight', 'euclid', 'Even pulses, 0.5 to 24 per Time period.', 'Open.', '11 Euclidean patterns.'),
      ][b],
      colour(),
      a === 2 ? two('Sustain / fade', 'sustain', 'fade', 'Sustain time, 12 s down to 1 s.', 'Endless.', 'Fade in and out, up to 6 s.') : two(
        'Repeats / fade',
        'repeats',
        'fade',
        a === 1 ? 'Number of repeats, 16 down to 2.' : 'Number of repeats, 8 down to 1.',
        'Endless.',
        'Fade in and out, up to 6 s.',
      ),
      MIX,
    ];
  },
  value,
  start: [0.5, 0.7, 0.5, 0.5, 0.5, 0.5],
  examples: [
    { name: 'Ghost choir', knobs: [0.4, 0.7, 0.5, 0.4, 0.8, 0.6], sw: [1, 1] },
    { name: 'Frozen rhythm', knobs: [0.5, 0.55, 0.3, 0.5, 0.2, 0.6], sw: [2, 0] },
    { name: 'Backwards room', knobs: [0.35, 0.2, 0.65, 0.7, 0.6, 0.5], sw: [0, 1] },
  ],
  detects: 'Level at which recording starts and ends.',
};

// ---- what a knob position means. Checked against the module code: test/values.test.ts
const PULSES = [0.5, 1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 16, 24];
const EUCLID = [[3, 8], [2, 5], [5, 12], [4, 9], [5, 9], [7, 12], [3, 5], [5, 8], [11, 15], [7, 9], [13, 15]];
const NOON = remap(0.5);
function value({ sw: [loops, mode], x, raw }: Setting, i: number): string {
  const v = x[i], t = fromNoon(v, 0.06);
  switch (i) {
    case 0:
      return bySide(v, () => `${percent(t)} half speed`, () => `${percent(t)} double speed`, t === 0);
    case 1: {
      const direction = v < 0.44 ? 'reverse' : 'forward';
      if (loops === 2) return isFree(v) ? 'free' : time(periodMs(v));
      return `${isFree(v) ? 'free' : time(periodMs(v))}, ${direction}`;
    }
    case 2: {
      if (mode === 2) { // uses the uncorrected position
        const s = fromNoon(raw[2], 0.04);
        if (s === 0) return '';
        if (raw[2] < 0.5) return `${count(PULSES[step(s, 13)], 'pulse')} per time`;
        const [hits, of] = EUCLID[step(s, 11)];
        return `${hits} hits in ${of}`;
      }
      const d = v - NOON, u = (Math.abs(d) - 0.04) / ((d > 0 ? 1 - NOON : NOON) - 0.04);
      if (u <= 0) return '';
      const [left, right] = mode === 0 ? ['timelines', 'odd cycles'] : ['degrade', 'glitch'];
      return `${d < 0 ? left : right} ${percent(u)}`;
    }
    case 3:
      return bySide(v, () => `BBD ${percent(t)}`, () => `tape ${percent(t)}`, t === 0);
    default: {
      if (v > 0.56) return `fade ${seconds(Math.max(0.003, 6 * t))}`;
      if (loops === 2) return v < 0.44 ? `sustain ${seconds(exponential(12, 1, t ** 1.5))}` : '';
      const s = fromNoon(raw[4], 0.06); // uses the uncorrected position
      return raw[4] < 0.5 && s > 0 ? count(Math.max(1, 8 - Math.floor(s * 8)) * (loops === 1 ? 2 : 1), 'repeat') : '';
    }
  }
}
