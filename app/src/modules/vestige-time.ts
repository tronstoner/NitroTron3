// Vestige's Time knob (src/core/blocks/dynquapoteg.h): noon 5 ms, then three
// logarithmic sections up to 8 s; the outer 2 % on each side = free loop length.
// v = the knob as the module sees it.
import { fromNoon } from '../lib/knob.ts';

export const isFree = (v: number) => v <= 0.02 || v >= 0.98;
export function periodMs(v: number) {
  const t = fromNoon(v, 0.06);
  const [from, to, x] = t < 0.15 ? [5, 100, t / 0.15] : t < 0.8 ? [100, 2000, (t - 0.15) / 0.65] : [2000, 8000, (t - 0.8) / 0.2];
  return from * Math.pow(to / from, x);
}
/** Distance from noon (0..0.5) at which the knob gives this time. */
export function positionOf(ms: number) {
  if (ms <= 5) return 0.06;
  const t = ms <= 100
    ? (0.15 * Math.log(ms / 5)) / Math.log(20)
    : ms <= 2000
    ? 0.15 + (0.65 * Math.log(ms / 100)) / Math.log(20)
    : 0.8 + (0.2 * Math.log(ms / 2000)) / Math.log(4);
  return 0.06 + 0.44 * t;
}
/** The parts of the time a phrase can be fitted to (src/core/blocks/grid_quantize.h). */
const PARTS: [string, number][] = [['1', 1], ['3/4', 0.75], ['2/3', 2 / 3], ['1/2', 0.5], ['1/3', 1 / 3], ['1/4', 0.25], ['1/6', 1 / 6], [
  '1/8',
  0.125,
]];
export function fit(playedMs: number, periodMs_: number) {
  const target = Math.min(playedMs, periodMs_);
  return PARTS.reduce((a, b) => (Math.abs(b[1] * periodMs_ - target) < Math.abs(a[1] * periodMs_ - target) ? b : a));
}

/** What the knob does, for the editor and the manual. */
export const TIME_TEXT = {
  between:
    'the knob sets a time from 5 ms to 8 s. Each phrase is fitted to that time or to 3/4, 2/3, 1/2, 1/3, 1/4, 1/6 or 1/8 of it, whichever is closest. Playing loops follow the knob, their pitch stays.',
  ends:
    'free. The loop is exactly as long as the phrase, up to 8 s, and its length becomes the new time. Loops already playing keep their length. LED 1 is inverted.',
  tap: 'Three taps on FS1 set the time instead, until the knob is moved.',
  freeze: 'Freeze: the knob sets the time base for Knob 3. Left and right are the same.',
};
