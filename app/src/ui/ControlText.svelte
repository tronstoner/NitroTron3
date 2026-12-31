<script lang="ts">
  import TimeText from './TimeText.svelte';
  import { nameOf, setSwitch } from '../lib/model.ts';
  import { side } from '../modules/index.ts';
  import { POSITIONS } from './positions.ts';
  import { type ControlId, editor, module, playing } from './state.svelte.ts';

  let { id }: { id: ControlId } = $props();
  const i = $derived(Number(id[1])), m = $derived(module()), s = $derived(playing());
  const k = $derived(id[0] === 'k' ? m.knobs(s)[i] : null), active = $derived(k ? side(m, s, i, k) : 0);
  const foot = $derived(m.feet[i]);
</script>

{#snippet options(names: string[], at: number)}
  <div class="opts">
    {#each names as name, j (j)}
      <button data-set="{i},{j}" aria-pressed={at === j} onclick={() => setSwitch(editor, i, j)}><i>{POSITIONS[j]}</i>{name}</button>
    {/each}
  </div>
{/snippet}

{#if k}
  {#if k.type !== 'two'}
    {k.text}
  {:else if k.time}
    <TimeText v={s.x[i]} freeze={k.time === 'freeze'} />
  {:else}
    <dl>
      {#each [['Left', k.leftText, -1], ['Noon', k.noonText, 0], ['Right', k.rightText, 1]] as [where, text, at] (at)}
        <dt>{where}</dt><dd class={{ now: active === at }}>{text}</dd>
      {/each}
    </dl>
  {/if}
{:else if id[0] === 's'}
  {#if i < 2}
    {const w = $derived(m.switches[i])}
    {@render options(w.positions, s.sw[i])}
    {#if w.texts[s.sw[i]]}<div style="margin-top:5px">{w.texts[s.sw[i]]}</div>{/if}
  {:else}
    {@render options([0, 1, 2].map((j) => nameOf(editor, j)), editor.slot)}
  {/if}
  <div class="note" style="margin-top:4px">Switch {i + 1}</div>
{:else}
  <dl>
    {#if foot.tap}<dt>Tap</dt><dd>{foot.tap}</dd>{/if}
    {#if foot.hold}<dt>Hold</dt><dd>{foot.hold === 'switch 1' ? `Set with Switch 1: ${m.switches[0].positions[s.sw[0]].toLowerCase()}` : foot.hold}</dd>{/if}
    {#if !foot.tap && !foot.hold}<dd style="grid-column:1/-1">No function in this module.</dd>{/if}
  </dl>
  <div class="note" style="margin-top:4px">FS1 + FS2, tap: preset mode. Hold 2 s: update mode.</div>
{/if}
