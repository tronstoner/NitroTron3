// The user manual: docs/manual/manual.md (written by hand) + control tables and pictures from the
// editor's module files -> docs/manual/USER_MANUAL.md, docs/manual/assets/. `make manual-v1` also
// makes the PDF. deno task manual [--check]: only compares the text with the committed one.
//
//   {{band <module>}}  {{pedal <module>}}  {{controls <module>}}  {{values <module> <knob> <left|right> <sw1> <sw2>}}
//   {{cover}}  {{legend}}  {{time}}  {{editor}}  {{sensitivity}}
import { MODULE_IDS, MODULES, reading, setting } from './src/modules/index.ts';
import type { Knob, Module, ModuleId } from './src/modules/types.ts';
import { TIME_TEXT } from './src/modules/vestige-time.ts';
import { FOOT_SYMBOL, knobSymbol, switchSymbol } from './src/ui/drawing.ts';

const dir = new URL('../docs/manual/', import.meta.url).pathname;
const POSITIONS = ['UP', 'MIDDLE', 'DOWN'];
// ---- symbols: the editor's own, as files ----
const symbols = new Map<string, string>();
function symbol(name: string, inner: string, className = 'ctl-icon') {
  symbols.set(name, `<svg xmlns="http://www.w3.org/2000/svg" viewBox="-60 -60 120 120">${inner}</svg>\n`);
  return `![](assets/${name}.svg){.${className}}`;
}
function knobIcon(k: Knob, className?: string) {
  if (k.type === 'unused') return '';
  const n = k.type === 'steps' || k.type === 'two' ? k.steps ?? 0 : 0;
  return symbol(k.type === 'two' && k.time ? 'knob-time' : `knob-${k.type}${n ? '-' + n : ''}`, knobSymbol(k), className);
}
const switchIcon = (position: number) => symbol('switch-' + POSITIONS[position].toLowerCase(), switchSymbol(position));
const FOOT = () => symbol('footswitch', FOOT_SYMBOL);
function legend() {
  const row = (k: Knob, t: string) => `| ${knobIcon(k, 'icon-legend')} | ${t} |`;
  return [
    row(
      { type: 'two', name: '', left: '', right: '', leftText: '', noonText: '', rightText: '' },
      'Two directions: different functions left and right of noon, the centre position',
    ),
    row({ type: 'one', name: '', label: '', text: '' }, 'One direction: minimum to maximum'),
    row({ type: 'steps', name: '', steps: 7, label: '', text: '' }, 'Stepped: one mark for each value, up to 15 marks'),
    row(
      { type: 'two', name: '', left: '', right: '', leftText: '', noonText: '', rightText: '', time: 'loop' },
      'Two directions with a special function at the end stops (Vestige, Knob 2)',
    ),
  ].join('\n');
}

// ---- one knob in every switch position ----
interface Variant {
  sw: [number, number];
  zone: string;
  knob: Knob;
}
/** Armitage: some knobs also depend on Knob 1. Its zones, by Switch 1. */
function zones(m: Module, sw1: number): { name: string; at: number }[] {
  if (m.id !== 'armitage' || sw1 === 0) return [{ name: '', at: 0.5 }];
  const found: { name: string; at: number }[] = [];
  for (let at = 0.01; at < 1; at += 0.01) {
    const name = reading(m, setting([sw1, 1], [at, 0.5, 0.5, 0.5, 0.5, 0.5], 'bass'), 0);
    if (found.at(-1)?.name !== name) found.push({ name, at: at + 0.02 });
  }
  return found;
}
function variants(m: Module, i: number): Variant[] {
  const all: Variant[] = [];
  for (let a = 0; a < 3; a++) {
    for (let b = 0; b < 3; b++) {
      for (const z of zones(m, a)) {
        all.push({ sw: [a, b], zone: z.name, knob: m.knobs(setting([a, b], [z.at, 0.5, 0.5, 0.5, 0.5, 0.5], 'bass'))[i] });
      }
    }
  }
  return all;
}
/** What the manual says about it; the short label on the pedal does not count. */
const meaning = (k: Knob) => JSON.stringify(k.type === 'two' ? [k.name, k.leftText, k.noonText, k.rightText, k.time] : [k.type, k.name, k.text]);
const icons = (k: Knob) => knobIcon(k);

const row = (label: string, t: string) => `<span class="line"><span class="side">${label}</span>${t}</span>`;
const where = (t: string) => `<span class="pos">${t}</span>`;
function text(k: Knob): string {
  if (k.type !== 'two') return `<span class="block">${k.text}</span>`;
  if (k.time === 'freeze') return `<span class="block">${TIME_TEXT.freeze.replace('Freeze: the', 'The')}</span>`;
  const [left, noon, right] = k.time ? ['Reverse playback.', '5 ms, the shortest time.', 'Forward playback.'] : [k.leftText, k.noonText, k.rightText];
  const sides = row('Left', left) + row('Noon', noon) + row('Right', right);
  return k.time ? `${sides}<span class="block">See _Time_.</span>` : sides;
}
const list = (w: string[]) => (w.length < 2 ? w.join('') : w.slice(0, -1).join(', ') + ' and ' + w.at(-1));

function knobRow(m: Module, i: number): string {
  const all = variants(m, i), groups = new Map<string, Variant[]>();
  for (const v of all) groups.set(meaning(v.knob), [...(groups.get(meaning(v.knob)) ?? []), v]);
  const names = [...new Set(all.filter((v) => v.knob.type !== 'unused').map((v) => v.knob.name))];
  const sameIcons = new Set([...groups.values()].map((g) => icons(g[0].knob)).filter(Boolean)).size === 1;
  const lines: string[] = [];
  const shown = sameIcons ? icons(all.find((v) => v.knob.type !== 'unused')!.knob) + ' ' : '';
  for (const g of groups.values()) {
    const k = g[0].knob, heads: string[] = [];
    if (groups.size > 1) {
      for (const which of [0, 1]) {
        const on = [0, 1, 2].filter((p) => g.some((v) => v.sw[which] === p));
        if (on.length < 3) {
          heads.push(`SW${which + 1} ${on.map((p) => POSITIONS[p]).join(' / ')}${on.length === 1 ? ' ' + m.switches[which].positions[on[0]] : ''}`);
        }
      }
      const here = [...new Set(g.map((v) => v.zone))].filter(Boolean),
        there = new Set(all.filter((v) => g.some((w) => w.sw[0] === v.sw[0])).map((v) => v.zone));
      if (here.length && here.length < there.size) heads.push(here.length > 3 ? 'other wavetables' : list(here));
    }
    const name = names.length > 1 && k.type !== 'unused' ? `**${k.name}**` : '', own = sameIcons ? '' : icons(k);
    const head = [heads.length ? where(heads.join(', ')) : '', own, name].filter(Boolean).join(' ');
    lines.push((head ? `<span class="block">${head}</span>` : '') + text(k).replace('in this SW1 position', 'in this position'));
  }
  // "Filter" and "Filter / fold" -> Filter / fold
  const parts = [
    ...new Set(names.flatMap((n) => n.split(' / ')).map((n, j) => (j && !/^[A-Z]{2}/.test(n) ? n.charAt(0).toLowerCase() + n.slice(1) : n))),
  ];
  const title = parts.filter((n, j) => !parts.slice(0, j).some((o) => o.toLowerCase() === n.toLowerCase())).join(' / ');
  return `| ${shown}**${title}**<br/><span class="ctl-id">Knob ${i + 1}</span> | ${lines.join('')} |`;
}
function switchRow(m: Module, i: number): string {
  const w = m.switches[i];
  const lines = w.positions.map((p, j) => {
    const t = [`${p}: `, `${p}ed: `, `${p}. `].reduce((t, start) => (t.startsWith(start) ? t.slice(start.length) : t), w.texts[j]);
    return `<span class="block">${switchIcon(j)} ${where(`${POSITIONS[j]} ${p}`)} ${t.charAt(0).toUpperCase() + t.slice(1)}</span>`;
  });
  return `| **${w.name}**<br/><span class="ctl-id">Switch ${i + 1}</span> | ${lines.join('')} |`;
}
const controls = (m: Module) =>
  ['| CONTROL | FUNCTION |', '|---|---|', ...[0, 1, 2, 3, 4, 5].map((i) => knobRow(m, i)), switchRow(m, 0), switchRow(m, 1)].join('\n');

/** All values of a stepped side of a knob, from noon to the end stop. */
function values(m: Module, knob: number, side: string, sw: [number, number]): string {
  const seen: string[] = [];
  for (let d = 0.03; d <= 0.5; d += 0.001) {
    const k = [0.5, 0.5, 0.5, 0.5, 0.5, 0.5];
    k[knob - 1] = side === 'left' ? 0.5 - d : 0.5 + d;
    const r = reading(m, setting(sw, k, 'bass'), knob - 1);
    if (/\d/.test(r) && !seen.includes(r)) seen.push(r);
  }
  const unit = / (pulses?) per time$/;
  return unit.test(seen[0]) ? seen.map((s) => s.replace(unit, '')).join(', ') : seen.join(', ');
}

const pictures = (ids: ModuleId[]) => ids.map((id) => `<img src="assets/pedal-${id}.png" alt="${MODULES[id].name}"/>`).join('');
export function manual(source: string): string {
  const made = source.replace(/\{\{(\w+)(?: ([^}]*))?\}\}/g, (_, what: string, rest = '') => {
    const w = rest.split(' '), m = MODULES[w[0] as ModuleId];
    switch (what) {
      case 'controls':
        return controls(m);
      case 'pedal':
        return `![${m.name}: pedal layout](assets/pedal-${m.id}.png){.pedal-layout}`;
      case 'values':
        return values(m, Number(w[1]), w[2], [Number(w[3]), Number(w[4])]);
      case 'cover':
        return `<div class="cover">${pictures(MODULE_IDS)}</div>`;
      case 'band':
        return `# ![${m.name.toUpperCase()}](assets/band-${m.id}.png){.band}`;
      case 'time':
        return `![Scale of the Time knob](assets/time.png){.time}\n\n**Between the end stops:** ${TIME_TEXT.between}\n\n**At either end stop:** ${TIME_TEXT.ends}`;
      case 'legend':
        return legend();
      case 'editor':
        return '![The editor](assets/editor.png){.screen}';
      case 'sensitivity':
        return MODULE_IDS.map((id) => `| **${MODULES[id].name}** | ${MODULES[id].detects} |`).join('\n');
    }
    throw new Error('unknown: ' + what);
  });
  return made.replace(/(\d) (s|ms|Hz|kHz|dB|cents|semitones|seconds)\b/g, '$1\u00a0$2').replace(
    /\| \*\*(Footswitch [12][^|]*?)\*\* \|/g,
    (_, t) => `| ${FOOT()} **${t}** |`,
  ).replace(/\n---\n\n\{\{/, '\n---\n\n{{').replace(
    '---\n\n<div',
    '---\n\n<!-- Made by app/manual.ts from manual.md: edit that file, or the texts in app/src/modules. -->\n\n<div',
  );
}

async function photograph() {
  const { startChrome, sleep } = await import('./test/chrome.ts');
  const root = new URL('../docs/editor/', import.meta.url).pathname;
  const TYPES: Record<string, string> = { html: 'text/html', js: 'text/javascript', css: 'text/css', json: 'application/json' };
  const server = Deno.serve({ port: 0, hostname: '127.0.0.1', onListen() {} }, async (r) => {
    const f = new URL(r.url).pathname.slice(1) || 'index.html';
    try {
      return new Response(await Deno.readFile(root + f), { headers: { 'content-type': TYPES[f.split('.').pop()!] ?? '' } });
    } catch {
      return new Response('', { status: 404 });
    }
  });
  const { cmd, ev, stop } = await startChrome();
  await cmd('Emulation.setDeviceMetricsOverride', { width: 1100, height: 1000, deviceScaleFactor: 2, mobile: false });
  const save = async (name: string, q: string, around = 0) => {
    const b = JSON.parse(await ev(`JSON.stringify(document.querySelector('${q}').getBoundingClientRect())`));
    const { data } = await cmd('Page.captureScreenshot', {
      clip: { x: b.x - around, y: b.y - around, width: b.width + 2 * around, height: b.height + 2 * around, scale: 1 },
    });
    await Deno.writeFile(`${dir}assets/${name}.png`, Uint8Array.from(atob(data), (c) => c.charCodeAt(0)));
  };
  for (const id of MODULE_IDS) {
    await cmd('Page.navigate', { url: 'about:blank' });
    await cmd('Page.navigate', { url: `http://127.0.0.1:${server.addr.port}/` });
    await sleep(700);
    if (id === 'bordun') {
      await ev(`document.querySelector('.sheet').style.cssText = 'min-height:0;padding-bottom:20px'`);
      await save('editor', '.sheet');
    }
    // a loaded module where it is, the others on the first position
    const slot = Math.max(0, ['bordun', 'sprawl', 'schism'].indexOf(id));
    const click = async (q: string) => {
      await ev(`document.querySelector('${q}')?.click()`);
      await sleep(100);
    };
    await click('[data-slot="2"]');
    await click('[data-slot="0"]');
    if (slot) await click(`[data-slot="${slot}"]`);
    else if (id !== 'bordun') {
      await click('[data-slot="0"]');
      await click(`[data-use="${id}"]`);
    }
    await click('[data-row][aria-expanded=true]'); // nothing selected
    await save('pedal-' + id, '.pedal svg');
    if (id === 'vestige') {
      await click('[data-row="k1"]');
      await save('time', '.ctl .time', 8);
    }
    await click(`[data-slot="${slot === 1 ? 2 : 1}"]`); // not selected: the band without "Change"
    await save('band-' + id, `[data-slot="${slot}"]`);
  }
  await stop();
  await server.shutdown();
}

if (import.meta.main) {
  const made = manual(await Deno.readTextFile(dir + 'manual.md')), file = dir + 'USER_MANUAL.md';
  if (Deno.args.includes('--check')) {
    if (made !== (await Deno.readTextFile(file))) {
      console.error('The manual is older than the texts: make manual-v1');
      Deno.exit(1);
    }
  } else {
    await Deno.mkdir(dir + 'assets', { recursive: true });
    await Deno.writeTextFile(file, made);
    for (const [name, svg] of symbols) await Deno.writeTextFile(`${dir}assets/${name}.svg`, svg);
    if (!Deno.args.includes('--text')) await photograph();
  }
}
