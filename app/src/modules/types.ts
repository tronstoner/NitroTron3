// What the editor knows about a module. One file per module; the texts follow the
// user manual: what a control does, range, noon.
import { atNoon } from '../lib/knob.ts';

export type ModuleId = 'bordun' | 'sprawl' | 'schism' | 'armitage' | 'mnemonic' | 'vestige';
export type Instrument = 'bass' | 'guitar';

interface Common {
  name: string;
}
/** Two directions around noon. left / right: short, for the pedal label. The others: full text. */
export interface TwoSided extends Common {
  type: 'two';
  left: string;
  right: string;
  leftText: string;
  noonText: string;
  rightText: string;
  /** number of steps, if stepped */ steps?: number;
  /** what the value line says at noon, if not the start of noonText */ noon?: string;
  /** Vestige's Time knob, which has its own scale */ time?: 'loop' | 'freeze';
}
/** One direction. label: short, "from → to". */
export interface OneWay extends Common {
  type: 'one';
  label: string;
  text: string;
}
/** Fixed positions. */
export interface Stepped extends Common {
  type: 'steps';
  steps: number;
  label: string;
  text: string;
}
export interface Unused extends Common {
  type: 'unused';
  label: string;
  text: string;
}
export type Knob = TwoSided | OneWay | Stepped | Unused;

export interface Switch {
  name: string;
  positions: [string, string, string];
  texts: [string, string, string];
}
/** 'switch 1' = what Switch 1 selects. */
export interface Foot {
  tap?: string;
  hold?: string | 'switch 1';
}

export interface Setting {
  sw: [number, number];
  /** measured position of each knob */ raw: number[];
  /** as the module sees it, see knob.ts */ x: number[];
  instrument: Instrument;
}
export interface Example {
  name: string;
  knobs: number[];
  sw: [number, number];
}

export interface Module {
  id: ModuleId;
  name: string;
  type: string;
  about: string;
  /** Same number as kControlRevision in pedals/unified/harness.h: raised when a control changes its job. */
  revision: number;
  colours: { body: string; ink: string; knob: string; pointer?: string; band: string; bandText: string };
  icon: string;
  switches: [Switch, Switch];
  feet: [Foot, Foot];
  knobs(s: Setting): Knob[];
  /** Setting of knob i in musical units; '' = at noon. Knob 6 is the same everywhere. */
  value(s: Setting, i: number): string;
  start: number[];
  examples: Example[];
  /** Settings page: what the input sensitivity moves. */
  detects: string;
}

// ---- short forms for the module files ----
export const two = (
  name: string,
  left: string,
  right: string,
  leftText: string,
  noonText: string,
  rightText: string,
  more: Partial<TwoSided> = {},
): Knob => ({ type: 'two', name, left, right, leftText, noonText, rightText, ...more });
export const one = (name: string, label: string, text: string): Knob => ({ type: 'one', name, label, text });
export const steps = (name: string, n: number, label: string, text: string): Knob => ({ type: 'steps', name, steps: n, label, text });
export const unused = (name: string): Knob => ({ type: 'unused', name, label: 'no function', text: 'No function in this SW1 position.' });

export const MIX = one('Mix', 'dry → wet', 'Dry instrument to effect only, equal-power crossfade.');
export const colour = () =>
  two(
    'Colour',
    'BBD',
    'tape',
    'Bucket-brigade delay sound: reduced sample rate, crushing, unstable clock.',
    'Clean.',
    'Tape sound: saturation, wow and flutter, treble loss.',
  );

/** left / right text by side, '' at noon. */
export const bySide = (x: number, left: () => string, right: () => string, noon = atNoon(x)) => (noon ? '' : x < 0.5 ? left() : right());
