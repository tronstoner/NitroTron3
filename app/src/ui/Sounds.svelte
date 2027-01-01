<script lang="ts">
  import { bank, canSave, isOlder, overwrites } from '../lib/model.ts';
  import { canStepBack, editor, load, module, save, stepBack } from './state.svelte.ts';

  const b = $derived(bank(editor)), isChanged = $derived(b.changed);
  let asking = $state(0);                                  // the preset whose Save waits for a second click
  const isOn = (n: number) => (n === 0 ? b.loaded.from === 'current' : b.loaded.from === 'preset' && b.loaded.n === n);
  const isExample = (n: number) => b.loaded.from === 'example' && b.loaded.n === n;
  const stateText = (n: number) => (n === 0 ? '' : !b.presets[n - 1] ? 'empty' : isOn(n) && isChanged ? 'changed' : isOlder(editor, b.presets[n - 1]) ? 'older version' : 'saved');
  function store(n: 1 | 2) {
    if (asking !== n && overwrites(editor, n)) { asking = n; return; }
    asking = 0;
    save(n);
  }
  // any other click withdraws the question
  const elsewhere = (e: MouseEvent) => { if (asking && !(e.target as Element).closest?.(`[data-save="${asking}"]`)) asking = 0; };
  function shortcut(e: KeyboardEvent) {
    if (e.key.toLowerCase() !== 'z' || !(e.metaKey || e.ctrlKey) || e.shiftKey || e.altKey || document.querySelector('dialog[open]')) return;
    e.preventDefault();
    stepBack();
  }
</script>

<svelte:window onclickcapture={elsewhere} onkeydown={shortcut} />
<div class="snds" role="group" aria-label="Sounds">
  {#each [0, 1, 2] as n (n)}
    <div class={{ on: isOn(n), asking: asking > 0 && asking === n }}>
      <button data-snd={n} aria-pressed={isOn(n)} disabled={n > 0 && !b.presets[n - 1]} onclick={() => load(n === 0 ? { from: 'current' } : { from: 'preset', n: n as 1 | 2 })}>
        {n === 0 ? 'Current' : `Preset ${n}`}<small>{stateText(n)}</small>
      </button>
      {#if n > 0}<button class="sv" data-save={n} disabled={!canSave(editor)} onclick={() => store(n as 1 | 2)}>{asking === n ? 'Overwrite?' : 'Save'}</button>{/if}
    </div>
  {/each}
  <button class="back" data-act="back" disabled={!canStepBack()} onclick={stepBack}>
    <svg viewBox="0 0 24 24" width="18" height="18" aria-hidden="true"><path d="M9 4L3 10l6 6M4 10h10a5.5 5.5 0 0 1 0 11H9" fill="none" stroke="currentColor" stroke-width="3" /></svg><small>Undo</small>
  </button>
</div>
<div class="exs" role="group" aria-label="Example sounds">
  <span><b>Examples</b><small>{b.loaded.from === 'example' && isChanged ? 'changed' : ''}</small></span>
  {#each module().examples as x, n (x.name)}
    <button data-ex={n} aria-pressed={isExample(n)} onclick={() => load({ from: 'example', n })}>{x.name}</button>
  {/each}
</div>
