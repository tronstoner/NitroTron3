// Shapes of the pedal drawing: torn paper, the manual's knob icons, the enclosure.
import type { Knob } from '../modules/types.ts';

export const INK = '#161616', PAPER = '#f7f5ef';
export const HEAVY = 'Impact,Haettenschweiler,Arial Narrow Bold,sans-serif';

/** A paper rectangle with torn edges. The same seed gives the same tear. */
export function torn(x: number, y: number, w: number, h: number, rough: number, seed: number) {
  let n = seed * 7919 + 1;
  const jitter = () => ((n = (n * 16807) % 2147483647) / 2147483647 - 0.5) * rough;
  const p: [number, number][] = [], nx = Math.max(3, Math.round(w / 13)), ny = Math.max(1, Math.round(h / 15));
  for (let i = 0; i <= nx; i++) p.push([x + (w * i) / nx, y + jitter()]);
  for (let i = 1; i <= ny; i++) p.push([x + w + jitter(), y + (h * i) / ny]);
  for (let i = nx - 1; i >= 0; i--) p.push([x + (w * i) / nx, y + h + jitter()]);
  for (let i = ny - 1; i > 0; i--) p.push([x + jitter(), y + (h * i) / ny]);
  return 'M' + p.map((q) => q.map((v) => v.toFixed(1)).join(' ')).join('L') + 'z';
}

/** The same tear as a CSS clip-path, for an element of any size: top and bottom torn, `inset` px in. */
export function tornClip(rough: number, seed: number, inset = 0, sides = false) {
  let n = seed * 7919 + 1;
  const px = () => (inset + (((n = (n * 16807) % 2147483647) / 2147483647) * rough)).toFixed(1) + 'px';
  const at = Array.from({ length: 25 }, (_, i) => `${(i * 100) / 24}%`), side = ['25%', '50%', '75%'];
  return `polygon(${
    [
      ...at.map((x) => `${x} ${px()}`),
      ...(sides ? side.map((y) => `calc(100% - ${px()}) ${y}`) : []),
      ...at.toReversed().map((x) => `${x} calc(100% - ${px()})`),
      ...(sides ? side.toReversed().map((y) => `${px()} ${y}`) : []),
    ].join(',')
  })`;
}

let canvas: CanvasRenderingContext2D | undefined;
/** Width of a text in the pedal's label type. */
export function textWidth(text: string, size: number) {
  canvas ??= document.createElement('canvas').getContext('2d')!;
  canvas.font = '700 100px Arial,Helvetica,sans-serif';
  return (canvas.measureText(text).width * size) / 100;
}
/** Largest size up to `max` at which a text fits (0.602 = a wide average letter). */
export const fitText = (text: string, width: number, max: number) => Math.min(max, width / (Math.max(1, text.length) * 0.602));

const at = (r: number, deg: number) => [r * Math.sin((deg * Math.PI) / 180), -r * Math.cos((deg * Math.PI) / 180)].map((v) => v.toFixed(2)).join(' ');
/** The icon around a knob: start tick + arrow = one direction, noon tick + two arrows = two, ticks = steps, blocks = Vestige's free ends. */
export function rangeIcon(k: Knob, r: number, colour: string) {
  if (k.type === 'unused') return '';
  const w = r > 45 ? 5 : 7;
  const arc = (a: number, b: number, width = w) =>
    `<path d="M${at(r, a)}A${r} ${r} 0 ${b - a > 180 ? 1 : 0} 1 ${at(r, b)}" fill="none" stroke="${colour}" stroke-width="${width}"/>`;
  const tick = (deg: number, l = 8) => `<path d="M${at(r - l, deg)}L${at(r + l, deg)}" stroke="${colour}" stroke-width="${w}"/>`;
  const arrow = (deg: number, dir: number) => `<path d="M${at(r - 8, deg)}L${at(r + 8, deg)}L${at(r, deg + dir * 17)}z" fill="${colour}"/>`;
  if (k.type === 'one') return tick(-135) + arc(-137, 118) + arrow(117, 1);
  if (k.type === 'two' && k.time) return arc(-112, 112) + tick(0, 9) + arc(-139, -120, 15) + arc(120, 139, 15);
  const n = Math.min(k.steps ?? 0, 15);
  if (n) return Array.from({ length: n }, (_, i) => tick(-135 + (270 * i) / (n - 1), k.type === 'two' && i === (n - 1) / 2 ? 10 : 5)).join('');
  return arc(-118, 118) + tick(0, 9) + arrow(-117, -1) + arrow(117, 1);
}

/** Colours and dirt of a module's enclosure for an element with class "mc". */
export const enclosureStyle = (c: { body: string; ink: string }) =>
  `--b:${c.body};--i:${c.ink};--dirt:var(--dirt-${brightness(c.body) < 0.3 ? 'light' : 'dark'})`;

/** The small symbols of the control list, also used in the manual. `turned` = position of the switch. */
export const knobSymbol = (k: Knob) => `${rangeIcon(k, 44, INK)}<circle r="19" fill="${k.type === 'unused' ? '#ddd' : '#aaa'}"/>`;
export const switchSymbol = (turned: number) =>
  `<rect x="-18" y="-48" width="36" height="96" rx="18" fill="#aaa"/><circle cy="${[-30, 0, 30][turned]}" r="18" fill="${INK}"/>`;
export const FOOT_SYMBOL = `<circle r="44" fill="#aaa"/><circle r="25" fill="#fff" stroke="${INK}" stroke-width="7"/>`;

export const brightness = (hex: string) => {
  const n = parseInt(hex.slice(1), 16);
  return ((n >> 16) * 0.3 + ((n >> 8) & 255) * 0.59 + (n & 255) * 0.11) / 255;
};
/** Colour towards black (t < 0) or white (t > 0). */
const tone = (hex: string, t: number) => {
  const n = parseInt(hex.slice(1), 16), f = (c: number) => Math.round(t < 0 ? c * (1 + t) : c + (255 - c) * t);
  return `rgb(${f(n >> 16)},${f((n >> 8) & 255)},${f(n & 255)})`;
};

/** The enclosure: a rounded face and its two visible walls (right in shade, bottom in light), seen slightly from the upper left. */
export function enclosure(c: string, dark: boolean) {
  const x = 10, y = 8, w = 424, h = 726, r = 32, dx = 17, dy = 25, R = x + w, B = y + h;
  const L = Math.hypot(dx, dy), nx = (dy / L) * r, ny = (-dx / L) * r, q = r * Math.SQRT1_2;
  const P = (a: number, b: number) => a.toFixed(1) + ' ' + b.toFixed(1), A = (a: number, b: number) => `A${r} ${r} 0 0 1 ${P(a, b)}`;
  const t = [R - r + nx, y + r + ny], b = [x + r - nx, B - r - ny], m = [R - r + q, B - r + q]; // where the walls leave the face, and the corner between them
  const right = `M${P(t[0], t[1])}L${P(t[0] + dx, t[1] + dy)}${A(R + dx, y + r + dy)}V${B - r + dy}${A(m[0] + dx, m[1] + dy)}L${
    P(m[0], m[1])
  }A${r} ${r} 0 0 0 ${P(R, B - r)}V${y + r}A${r} ${r} 0 0 0 ${P(t[0], t[1])}z`;
  const bottom = `M${P(m[0], m[1])}L${P(m[0] + dx, m[1] + dy)}${A(R - r + dx, B + dy)}H${x + r + dx}${A(b[0] + dx, b[1] + dy)}L${
    P(b[0], b[1])
  }A${r} ${r} 0 0 0 ${P(x + r, B)}H${R - r}A${r} ${r} 0 0 0 ${P(m[0], m[1])}z`;
  const face = (i: number, more: string) => `<rect x="${x + i}" y="${y + i}" width="${w - 2 * i}" height="${h - 2 * i}" rx="${r - i}" ${more}/>`;
  return `<pattern id="hr" width="5" height="5" patternUnits="userSpaceOnUse" patternTransform="rotate(-52)"><path d="M0 2h5" stroke="${INK}" stroke-width="3"/></pattern>
  <pattern id="hb" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(-62)"><path d="M0 2h7" stroke="${INK}" stroke-width="1.1"/></pattern>
  <g filter="url(#rough)"><path d="${right}${bottom}" fill="${INK}" stroke="${INK}" stroke-width="9" stroke-linejoin="round"/>${
    face(0, `fill="${INK}" stroke="${INK}" stroke-width="9"`)
  }
  <path d="${right}" fill="${dark ? tone(c, 0.12) : tone(c, -0.42)}"/><path d="${right}" fill="url(#hr)"/>
  <path d="${bottom}" fill="${dark ? tone(c, 0.26) : tone(c, -0.14)}"/><path d="${bottom}" fill="url(#hb)"/>
  ${face(0, `fill="${c}" stroke="${dark ? tone(c, 0.38) : INK}" stroke-width="3.5"`)}
  <path d="M${P(x + 6, B - r - 20)}V${y + r}A${r - 6} ${r - 6} 0 0 1 ${P(x + r, y + 6)}H${R - r - 20}" fill="none" stroke="${
    tone(c, dark ? 0.3 : 0.6)
  }" stroke-width="3" stroke-linecap="round"/></g>
  <clipPath id="face">${face(2, '')}</clipPath>${face(3, 'filter="url(#dirt)" opacity=".7" style="pointer-events:none"')}`;
}
