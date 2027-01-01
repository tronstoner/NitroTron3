<!-- The pedal. First click selects a control and explains it; dragging a knob or a click on a switch changes it.
     With a finger every tap on a switch flips it, and only the knobs themselves stop the page from scrolling. -->
<script lang="ts">
  import { nameOf } from '../lib/model.ts';
  import { clamp01, toPosition, toRaw } from '../lib/knob.ts';
  import { reading, side } from '../modules/index.ts';
  import type { Foot, Knob } from '../modules/types.ts';
  import { isFree } from '../modules/vestige-time.ts';
  import { brightness, enclosure, fitText, HEAVY, INK, PAPER, rangeIcon, textWidth, torn } from './drawing.ts';
  import { POSITIONS } from './positions.ts';
  import { type ControlId, editor, module, playing, newTurn, setKnob, setSwitch, view } from './state.svelte.ts';

  const X = [90, 226, 362], KNOB_Y = [94, 258], SWITCH_Y = 410;
  const m = $derived(module()), s = $derived(playing()), knobs = $derived(m.knobs(s)), c = $derived(m.colours);
  const dark = $derived(brightness(c.body) < 0.3), dirt = $derived(dark ? 0.62 : 0.08);
  const body = $derived(enclosure(c.body, dark));
  // a label's edge: thick when selected, thin on light bodies
  const edge = (id: ControlId) =>
    view.selected === id ? { stroke: c.ink === '#f4f3ee' ? INK : c.ink, 'stroke-width': 4 } : brightness(c.body) > 0.85 ? { stroke: INK, 'stroke-width': 1.6 } : {};
  const switches = $derived([...m.switches, { name: 'Module', positions: [0, 1, 2].map((i) => nameOf(editor, i)) }]);
  const at = (i: number) => (i < 2 ? s.sw[i] : editor.slot);
  const footLines = (f: Foot) => (f.tap ? [f.tap, ...(f.hold ? [`hold: ${f.hold === 'switch 1' ? 'see SW1' : f.hold.toLowerCase()}`] : [])] : ['no function']);

  // the two words of a two-sided knob; the active one is inverted
  function words(k: Knob, i: number) {
    if (k.type !== 'two') return [];
    const size = fitText(k.left + k.right, 84, 11.5), active = side(m, s, i, k);
    return ([[k.left, -1], [k.right, 1]] as const).map(([word, dir]) => {
      const on = active === dir, text = k.time && on && isFree(s.x[i]) ? 'free' : word, w = textWidth(text, size) + 17;
      return { text, on, size, w, x: dir < 0 ? -61 : 61 - w, dir };
    });
  }

  let drag: { i: number; y: number; from: number; moved: boolean } | null = null;
  let touch = false;
  function down(e: PointerEvent, i: number) {
    touch = e.pointerType === 'touch';
    if (touch && !(e.target as Element).closest('.grip')) return; // perhaps the start of scrolling
    (e.currentTarget as Element).setPointerCapture(e.pointerId);
    view.selected = `k${i}`;
    newTurn();
    drag = { i, y: e.clientY, from: toPosition(s.raw[i]), moved: false };
  }
  function move(e: PointerEvent) {
    if (!drag || (!drag.moved && Math.abs(drag.y - e.clientY) < 3)) return;
    drag.moved = true;
    setKnob(drag.i, toRaw(clamp01(drag.from + (drag.y - e.clientY) / 160)));
  }
  /** A finger on a knob turns it instead of scrolling (touch-action does not work inside an SVG). */
  function holdPage(knob: Element) {
    const hold = (e: Event) => e.preventDefault();
    knob.addEventListener('touchstart', hold, { passive: false });
    return () => knob.removeEventListener('touchstart', hold);
  }
  function up(e: PointerEvent) {
    drag = null;
    reveal(e.currentTarget as Element);
  }
  /** Phone: the explanation at the bottom must not cover the control. */
  function reveal(control: Element) {
    requestAnimationFrame(() => {
      const panel = document.querySelector('.focus')?.getBoundingClientRect();
      if (!panel?.height) return;
      const over = control.getBoundingClientRect().bottom + 12 - panel.top;
      if (over > 0) scrollBy({ top: over, behavior: 'smooth' });
    });
  }
  const ARROWS: Record<string, number> = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 };
  let lastKey = 0;
  function knobKey(e: KeyboardEvent, i: number) {
    const d = ARROWS[e.key];
    if (!d && e.key !== 'Enter' && e.key !== ' ') return;
    e.preventDefault();
    view.selected = `k${i}`;
    if (e.timeStamp - lastKey > 800) newTurn();
    lastKey = e.timeStamp;
    if (d) setKnob(i, toRaw(clamp01(toPosition(s.raw[i]) + d * 0.025)));
  }
  function switchClick(e: MouseEvent, i: number) {
    const option = (e.target as Element).closest<SVGElement>('[data-opt]');
    if (touch || (!option && view.selected === `s${i}`)) setSwitch(i, (at(i) + 1) % 3);
    else if (option && view.selected === `s${i}`) setSwitch(i, Number(option.dataset.opt!.split(',')[1]));
    view.selected = `s${i}`;
    reveal(e.currentTarget as Element);
  }
  function switchKey(e: KeyboardEvent, i: number) {
    const d = ARROWS[e.key];
    if (!d && e.key !== 'Enter' && e.key !== ' ') return;
    e.preventDefault();
    if (d && view.selected === `s${i}`) setSwitch(i, Math.min(2, Math.max(0, at(i) - d)));
    view.selected = `s${i}`;
  }
  function footKey(e: KeyboardEvent, i: number) {
    if (e.key !== 'Enter' && e.key !== ' ') return;
    e.preventDefault();
    view.selected = `f${i}`;
  }
</script>

{#snippet label(x: number, y: number, text: string, size: number, fill = INK, anchor: 'start' | 'middle' | 'end' = 'middle')}
  <text {x} {y} font-size={size} font-weight="700" font-family="Arial,Helvetica,sans-serif" text-anchor={anchor} {fill}>{text}</text>
{/snippet}

<svg viewBox="0 0 462 772" role="group" aria-label="Pedal, {m.name}">
  <defs>
    <filter id="rough" x="-3%" y="-3%" width="106%" height="106%"><feTurbulence type="fractalNoise" baseFrequency=".045" numOctaves="4" seed="8" /><feDisplacementMap in="SourceGraphic" scale="4" xChannelSelector="R" yChannelSelector="G" /></filter>
    <filter id="dirt" x="0" y="0" width="100%" height="100%"><feTurbulence type="fractalNoise" baseFrequency=".55 .5" numOctaves="3" seed="5" /><feColorMatrix values="0 0 0 0 {dirt} 0 0 0 0 {dirt} 0 0 0 0 {dirt} 0 0 0 -19 5.7" /><feComposite in2="SourceGraphic" operator="in" /></filter>
  </defs>
  {@html body}

  {#each knobs as k, i (i)}
    {const x = $derived(X[i % 3])}{const y = $derived(KNOB_Y[Math.floor(i / 3)])}
    <g data-k={i} tabindex="0" role="slider" aria-label="Knob {i + 1}: {k.name}" aria-valuemin="0" aria-valuemax="100" aria-valuenow={Math.round(toPosition(s.raw[i]) * 100)} aria-valuetext={reading(m, s, i, k)}
      onpointerdown={(e) => down(e, i)} onpointermove={move} onpointerup={up} onpointercancel={() => (drag = null)} onclick={() => (view.selected = `k${i}`)} onkeydown={(e) => knobKey(e, i)}>
      <g transform="translate({x} {y})">
        <rect x="-66" y="-58" width="132" height="152" fill="transparent" />
        <g class="grip" {@attach holdPage}>
        <circle r="54" fill="transparent" />
        {@html rangeIcon(k, 46, c.ink)}
        <g filter="url(#rough)"><circle r="32" fill={c.knob} stroke={dark ? c.ink : 'none'} stroke-width="2.5" /></g>
        <path class="pointer" transform="rotate({(-135 + 270 * toPosition(s.raw[i])).toFixed(1)})" d="M0-9V-31" stroke={c.pointer ?? (dark ? c.ink : '#fff')} stroke-width="7" />
        </g>
        <g transform="rotate({[-1.6, 1.1, -0.7, 1.3, -1.2, 0.8][i]} 0 68)">
          <path d={torn(-64, 46, 128, 45, 3, 20 + i)} fill={PAPER} {...edge(`k${i}`)} />
          {@render label(0, 63, k.name.toUpperCase(), fitText(k.name, 120, 16))}
          {#if k.type === 'two'}
            {#each words(k, i) as w (w.dir)}
              {#if w.on}<rect x={w.x} y="71.5" width={w.w} height="14.5" fill={INK} />{/if}
              <path d={w.dir < 0 ? `M${w.x + 3} 78.5l7-4.5v9z` : `M${w.x + w.w - 3} 78.5l-7-4.5v9z`} fill={w.on ? PAPER : INK} />
              {@render label(w.dir < 0 ? w.x + 13 : w.x + w.w - 13, 82, w.text, w.size, w.on ? PAPER : INK, w.dir < 0 ? 'start' : 'end')}
            {/each}
          {:else}
            {@render label(0, 82, k.label, fitText(k.label, 120, 11.5))}
          {/if}
        </g>
      </g>
    </g>
  {/each}

  {#each switches as w, i (i)}
    {const p = $derived(at(i))}
    <g data-sw={i} tabindex="0" role="button" aria-label="Switch {i + 1}: {w.name}, {POSITIONS[p]}, {w.positions[p]}" onpointerdown={(e) => (touch = e.pointerType === 'touch')} onclick={(e) => switchClick(e, i)} onkeydown={(e) => switchKey(e, i)}>
      <g transform="translate({X[i]} {SWITCH_Y})">
        <rect x="-66" y="-44" width="132" height="92" fill="transparent" />
        <g transform="rotate({[1, -1.2, 0.9][i]})">
          <path d={torn(-64, -40, 128, 85, 3, 40 + i)} fill={PAPER} {...edge(`s${i}`)} />
          {@render label(17, -25, w.name.toUpperCase(), fitText(w.name, 86, 13))}
          <g filter="url(#rough)">
            <path d="M-58 8l7-12h15l7 12-7 12h-15z" fill={INK} />
            <path d="M-43 8V{[-18, 8, 34][p]}" stroke={INK} stroke-width="13" /><path d="M-43 8V{[-17, 8, 33][p]}" stroke={PAPER} stroke-width="5" />
            <circle cx="-43" cy={[-19, 8, 35][p]} r="8" fill={PAPER} stroke={INK} stroke-width="4" />
          </g>
          {#each w.positions as text, j (j)}
            <g data-opt="{i},{j}">
              <rect x="-28" y={-18 + j * 18} width="92" height="18" fill="transparent" />
              {#if j === p}<rect x="-25" y={-16 + j * 18} width="87" height="15.5" fill={INK} />{/if}
              {@render label(-21, -5 + j * 18, text, fitText(text, 81, 12), j === p ? PAPER : INK, 'start')}
            </g>
          {/each}
        </g>
      </g>
    </g>
  {/each}

  <g clip-path="url(#face)"><g filter="url(#rough)"><path d={torn(0, 472, 446, 80, 6, 60)} fill={INK} /><path d={torn(0, 475, 446, 74, 5, 61)} fill={c.band} /></g></g>
  <g transform="translate(28 484) scale(.74)" fill={c.bandText}>{@html m.icon}</g>
  <text x="106" y="533" font-size="57" font-family={HEAVY} fill={c.bandText} textLength={Math.min(312, m.name.length * 36)} lengthAdjust="spacingAndGlyphs">{m.name.toUpperCase()}</text>

  {#each m.feet as f, i (i)}
    {const x = $derived([84, 368][i])}{const lines = $derived(footLines(f))}
    <g data-f={i} tabindex="0" role="button" aria-label="Footswitch {i + 1}: {lines.join(', ')}" onclick={(e) => { view.selected = `f${i}`; reveal(e.currentTarget); }} onkeydown={(e) => footKey(e, i)}>
      <g filter="url(#rough)">
        <circle cx={x} cy="626" r="40" fill={c.knob} stroke={dark ? c.ink : 'none'} stroke-width="2.5" /><circle cx={x} cy="626" r="25" fill={PAPER} /><circle cx={x} cy="626" r="19" fill="none" stroke={INK} stroke-width="2.5" />
        <circle cx={i ? x - 72 : x + 72} cy="600" r="9" fill={PAPER} stroke={dark ? c.ink : INK} stroke-width="4" />
      </g>
      <g transform="rotate({i ? -1.3 : 1.1} {x} 698)">
        <path d={torn(x - (i ? 70 : 60), 676, 130, 12 + 15 * lines.length, 3, 70 + i)} fill={PAPER} {...edge(`f${i}`)} />
        {#each lines as text, j (j)}{@render label(x + (i ? -5 : 5), 690 + j * 15, text, fitText(text, 122, 12))}{/each}
      </g>
    </g>
  {/each}
  {@render label(226, 640, 'FS1 + FS2', 13, c.ink)}
  {@render label(226, 656, 'presets', 13, c.ink)}
</svg>
