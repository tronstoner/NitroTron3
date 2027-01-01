// The one place that turns numbers and dates into text. The locale is set here.
export const LOCALE = 'en-GB';

export const num = (v: number, digits = 0) =>
  new Intl.NumberFormat(LOCALE, { minimumFractionDigits: digits, maximumFractionDigits: digits }).format(v);

/** Milliseconds: 215 ms, 1.2 s, 14 s. */
export const time = (ms: number) => ms < 995 ? `${num(ms < 10 ? ms : Math.round(ms / 5) * 5)} ms` : `${num(ms / 1000, ms < 9950 ? 1 : 0)} s`;
export const seconds = (s: number) => time(s * 1000);

export const hz = (f: number) => f < 999.5 ? `${num(f, f < 9.95 ? 1 : 0)} Hz` : `${num(f / 1000, f < 9950 ? 1 : 0)} kHz`;

/** A share 0..1. Anything above zero shows at least 1 %. */
export const percent = (v: number) => `${num(Math.max(1, v * 100))} %`;

export const signed = (n: number, digits = 0) => (n > 0 ? '+' : n < 0 ? '−' : '') + num(Math.abs(n), digits);
export const semitones = (n: number) => (n ? `${signed(n)} semitone${Math.abs(n) === 1 ? '' : 's'}` : 'unison');
export const cents = (c: number) => `${signed(Math.round(c))} cents`;
export const decibel = (db: number) => (Math.abs(db) < 0.5 ? '0 dB' : `${signed(db)} dB`);
export const count = (n: number, one: string, more = one + 's') => `${n} ${n === 1 ? one : more}`;
export const capital = (s: string) => s.charAt(0).toUpperCase() + s.slice(1);

const NOTES = ['A', 'A♯', 'B', 'C', 'C♯', 'D', 'D♯', 'E', 'F', 'F♯', 'G', 'G♯'];
/** Note name, semitones counted from A. */
export const noteFromA = (semi: number) => NOTES[((semi % 12) + 12) % 12];

export const date = (d: Date) => new Intl.DateTimeFormat(LOCALE, { day: 'numeric', month: 'long', year: 'numeric' }).format(d);
export const dateTime = (d: Date) =>
  new Intl.DateTimeFormat(LOCALE, { day: 'numeric', month: 'long', year: 'numeric', hour: '2-digit', minute: '2-digit' }).format(d);
