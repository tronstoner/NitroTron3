<script lang="ts">
  import { bank, canSave, changed, load, overwrites, save } from '../lib/model.ts';
  import { editor, module } from './state.svelte.ts';

  const b = $derived(bank(editor)), isChanged = $derived(changed(editor));
  let asking = $state(0);                                  // the preset whose Save waits for a second click
  const isOn = (n: number) => (n === 0 ? b.loaded.from === 'current' : b.loaded.from === 'preset' && b.loaded.n === n);
  const isExample = (n: number) => b.loaded.from === 'example' && b.loaded.n === n;
  const stateText = (n: number) => (n === 0 ? '' : !b.presets[n - 1] ? 'empty' : isOn(n) && isChanged ? 'changed' : 'saved');
  function store(n: 1 | 2) {
    if (asking !== n && overwrites(editor, n)) { asking = n; return; }
    asking = 0;
    save(editor, n);
  }
  // any other click withdraws the question
  const elsewhere = (e: MouseEvent) => { if (asking && !(e.target as Element).closest?.(`[data-save="${asking}"]`)) asking = 0; };
</script>

<svelte:window onclickcapture={elsewhere} />
<div class="snds" role="group" aria-label="Sounds">
  {#each [0, 1, 2] as n (n)}
    <div class={{ on: isOn(n), asking: asking > 0 && asking === n }}>
      <button data-snd={n} aria-pressed={isOn(n)} disabled={n > 0 && !b.presets[n - 1]} onclick={() => load(editor, n === 0 ? { from: 'current' } : { from: 'preset', n: n as 1 | 2 })}>
        {n === 0 ? 'Current' : `Preset ${n}`}<small>{stateText(n)}</small>
      </button>
      {#if n > 0}<button class="sv" data-save={n} disabled={!canSave(editor)} onclick={() => store(n as 1 | 2)}>{asking === n ? 'Overwrite?' : 'Save'}</button>{/if}
    </div>
  {/each}
</div>
<div class="exs" role="group" aria-label="Example sounds">
  <span><b>Examples</b><small>{b.loaded.from === 'example' && isChanged ? 'changed' : ''}</small></span>
  {#each module().examples as x, n (x.name)}
    <button data-ex={n} aria-pressed={isExample(n)} onclick={() => load(editor, { from: 'example', n })}>{x.name}</button>
  {/each}
</div>
