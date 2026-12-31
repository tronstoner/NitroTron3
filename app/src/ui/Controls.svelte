<script lang="ts">
  import ControlText from './ControlText.svelte';
  import { nameOf } from '../lib/model.ts';
  import { reading } from '../modules/index.ts';
  import { INK, rangeIcon } from './drawing.ts';
  import { type ControlId, editor, module, playing, view } from './state.svelte.ts';

  const m = $derived(module()), s = $derived(playing()), knobs = $derived(m.knobs(s));
  const rows = $derived([
    ...knobs.map((k, i) => ({ id: `k${i}` as ControlId, name: k.name, value: reading(m, s, i, k) })),
    ...m.switches.map((w, i) => ({ id: `s${i}` as ControlId, name: w.name, value: w.positions[s.sw[i]] })),
    { id: 's2' as ControlId, name: 'Module', value: nameOf(editor, editor.slot) },
    ...m.feet.map((f, i) => ({ id: `f${i}` as ControlId, name: `Footswitch ${i + 1}`, value: f.tap ?? 'No function' })),
  ]);
  const selected = $derived(rows.find((r) => r.id === view.selected));
</script>

{#snippet icon(id: ControlId)}
  {const i = $derived(Number(id[1]))}
  <svg viewBox="-60 -60 120 120" aria-hidden="true">
    {#if id[0] === 'k'}
      {@html rangeIcon(knobs[i], 44, INK)}<circle r="19" fill={knobs[i].type === 'unused' ? '#ddd' : '#aaa'} />
    {:else if id[0] === 's'}
      <rect x="-18" y="-48" width="36" height="96" rx="18" fill="#aaa" /><circle cy={[-30, 0, 30][i < 2 ? s.sw[i] : editor.slot]} r="18" fill={INK} />
    {:else}
      <circle r="44" fill="#aaa" /><circle r="25" fill="#fff" stroke={INK} stroke-width="7" />
    {/if}
  </svg>
{/snippet}

<div>
  {#each rows as r (r.id)}
    <div class={['ctl', { on: view.selected === r.id }]}>
      <button data-row={r.id} aria-expanded={view.selected === r.id} onclick={() => (view.selected = view.selected === r.id ? '' : r.id)}>
        {@render icon(r.id)}<b>{r.name}</b><span class="val">{r.value}</span>
      </button>
      {#if view.selected === r.id}<div class="more"><ControlText id={r.id} /></div>{/if}
    </div>
  {/each}
</div>
<!-- phone: the explanation stays in view while turning -->
{#if selected}<div class="focus"><b>{selected.name}</b><div class="more"><ControlText id={selected.id} /></div></div>{/if}
