// Knob positions. RAW = what the pedal measures and stores, 0..1. The modules
// stretch it (src/core/util/knob_map.h, RemapKnob) because the pots do not reach
// the ends; a few functions use the raw value on purpose.
const MIN = 0.004, MAX = 0.964;
export const clamp01 = (v: number) => Math.min(1, Math.max(0, v));
export const remap = (raw: number) => clamp01((raw - MIN) / (MAX - MIN));

// Position as drawn and dragged: 0 = left stop, 0.5 = noon, 1 = right stop.
export const toPosition = (raw: number) => (raw <= 0.5 ? clamp01(raw) : clamp01(0.5 + ((raw - 0.5) * 0.5) / (MAX - 0.5)));
export const toRaw = (pos: number) => (pos <= 0.5 ? clamp01(pos) : 0.5 + (clamp01(pos) - 0.5) * 2 * (MAX - 0.5));

// ---- shapes the modules use ----
/** Distance from noon, 0..1, after a dead zone. */
export const fromNoon = (x: number, dead = 0) => clamp01((Math.abs(x - 0.5) - dead) / (0.5 - dead));
export const exponential = (from: number, to: number, t: number) => from * Math.pow(to / from, t);
export const step = (x: number, steps: number) => Math.min(steps - 1, Math.floor(x * steps));
/** Noon for a knob without its own dead zone: set to noon by eye, raw 0.48..0.52 (which the module reads as 0.496..0.538). */
export const atNoon = (x: number) => x >= remap(0.48) && x <= remap(0.52);
