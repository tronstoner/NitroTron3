<!-- Vestige's Time knob: two behaviours on one knob, so it gets its own scale and an example. -->
<script lang="ts">
  import { time } from '../lib/format.ts';
  import { fit, isFree, periodMs, positionOf } from '../modules/vestige-time.ts';

  let { v, freeze }: { v: number; freeze: boolean } = $props();
  const PLAYED = 1200;
  const free = $derived(isFree(v)), period = $derived(periodMs(v)), part = $derived(fit(PLAYED, period));
  const loop = $derived(free ? PLAYED : part[1] * period), longest = $derived(Math.max(free ? 0 : period, PLAYED));
  // place on the scale in %, z = distance from noon
  const at = (z: number) => 50 + z * 94;
  const thumb = $derived(v <= 0.02 ? 1.6 : v >= 0.98 ? 98.4 : at(v - 0.5));
  const MARKS: [number, string][] = [[0, '5 ms'], [-positionOf(100), '100 ms'], [positionOf(100), '100 ms'], [-positionOf(2000), '2 s'], [positionOf(2000), '2 s']];
</script>

{#snippet bar(label: string, ms: number, text: string, solid = false)}
  <span>{label}</span>
  <span class="bar"><i class={{ solid }} style:flex-basis="{((ms / longest) * 62).toFixed(1)}%"></i><span>{text}</span></span>
{/snippet}

<div class="scale">
  <i class="line"></i>
  {#each MARKS as [z, text] (z)}<i class="tick" style:left="{at(z)}%"></i><span class={{ left: z < -0.3, right: z > 0.3 }} style:left="{at(z)}%">{text}</span>{/each}
  <i class={['end', { solid: v <= 0.02 }]} style:left="0"></i><b style:left="0">Free</b>
  <i class={['end', { solid: v >= 0.98 }]} style:right="0"></i><b style:right="0">Free</b>
  <i class="thumb" style:left="{thumb}%"></i>
</div>
{#if freeze}
  <div>Freeze: the knob sets the time base for Knob 3. Left and right are the same.</div>
{:else}
  <div class="bars">
    {@render bar('Played', PLAYED, `${time(PLAYED)} (example)`)}
    {#if !free}{@render bar('Knob', period, time(period))}{/if}
    {@render bar('Loop', loop, time(loop) + (free ? ', as played' : part[1] === 1 ? '' : `, ${part[0]} of the time`), true)}
  </div>
{/if}
<div class={{ dim: free }}>
  <b>Between the end stops:</b> the knob sets a time from 5 ms to 8 s. Each phrase is fitted to that time or to 3/4, 2/3, 1/2, 1/3, 1/4, 1/6 or 1/8 of it,
  whichever is closest. Playing loops follow the knob, their pitch stays.
</div>
<div class={['gap', { dim: !free }]}>
  <b>At either end stop:</b> free. The loop is exactly as long as the phrase, up to 8 s, and its length becomes the new time. Loops already playing keep their
  length. LED 1 is inverted.
</div>
<div class="gap">Three taps on FS1 set the time instead, until the knob is moved.</div>

<style>
  b { font: inherit; font-weight: 700; }
  .gap { margin-top: 6px; }
  .dim { color: #666; }
  .scale { position: relative; height: 46px; font-size: 12.5px; }
  .scale > * { position: absolute; }
  .scale span { top: 23px; transform: translateX(-50%); white-space: nowrap; }
  .scale span.left { transform: translateX(-20%); }
  .scale span.right { transform: translateX(-80%); }
  .scale b { top: 23px; }
  .line { left: 5%; right: 5%; top: 11px; height: 3px; background: var(--ink); }
  .tick { top: 5px; width: 3px; height: 14px; margin-left: -1px; background: var(--ink); }
  .end { top: 3px; width: 3.2%; height: 18px; background: #fff; box-shadow: inset 0 0 0 2px var(--ink); }
  .thumb { top: 4px; width: 16px; height: 16px; margin-left: -8px; border-radius: 50%; background: var(--ink); box-shadow: 0 0 0 3px #fff; }
  .bars { display: grid; grid-template-columns: 52px 1fr; gap: 3px 8px; margin: 4px 0 10px; }
  .bar { display: flex; align-items: center; gap: 8px; }
  .bar i { flex: 0 0 auto; min-width: 3px; height: 13px; box-shadow: inset 0 0 0 2px var(--ink); }
  i.solid { background: var(--ink); }
</style>
