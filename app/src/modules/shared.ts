// Oscillator behaviour Bordun and Schism share (src/core/blocks/synth_osc_a.h, synth_osc_c.h).
// t = travel of that side, 0..1.
import { hz, percent } from '../lib/format.ts';

export const voices = (t: number) => (t < 0.3 ? 3 : t < 0.6 ? 5 : 7);
/** First the depth rises, then the speed. */
export const pulseWidth = (t: number) => (t < 0.4 ? `PWM, depth ${percent(t / 0.4)}` : `PWM, ${hz(0.2 + ((t - 0.4) / 0.6) * 1.8)}`);
