<script lang="ts">
  import { bank, canSave, isOlder, overwrites } from '../lib/model.ts';
  import { canStepBack, editor, load, module, save, stepBack } from './state.svelte.ts';

  const b = $derived(bank(editor)), isChanged = $derived(b.changed);
  let asking = $state(0);                                  // the preset whose Save waits for a second click
  let saved = $state(0), timer: ReturnType<typeof setTimeout> | undefined; // just stored: says so for a moment
  const isOn = (n: number) => (n === 0 ? b.loaded.from === 'current' : b.loaded.from === 'preset' && b.loaded.n === n);
  const isExample = (n: number) => b.loaded.from === 'example' && b.loaded.n === n;
  const stateText = (n: number) => (n === 0 ? '' : !b.presets[n - 1] ? 'empty' : isOn(n) && isChanged ? 'changed' : isOlder(editor, b.presets[n - 1]) ? 'older' : '');
  function store(n: 1 | 2) {
    if (asking !== n && overwrites(editor, n)) { asking = n; return; }
    asking = 0;
    save(n);
    saved = n;
    clearTimeout(timer);
    timer = setTimeout(() => (saved = 0), 1500);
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
<div class="snds">
  <b>Play</b>
  <div class="play" role="group" aria-label="Play">
    {#each [0, 1, 2] as n (n)}
      <button data-snd={n} aria-pressed={isOn(n)} disabled={n > 0 && !b.presets[n - 1]} onclick={() => load(n === 0 ? { from: 'current' } : { from: 'preset', n: n as 1 | 2 })}>
        Preset {n}{#if stateText(n)}<small>{stateText(n)}</small>{/if}
      </button>
    {/each}
  </div>
  <p>{b.loaded.from === 'current' ? 'Keeps every change.' : 'Changes are lost unless they are saved.'}</p>
  <b>{asking ? '' : 'Save as'}</b>
  <div class="save" role="group" aria-label="Save as">
    {#if asking}
      <span>Overwrite Preset {asking}?</span>
      <button data-save={asking} class="yes" onclick={() => store(asking as 1 | 2)}>Overwrite</button>
      <button data-act="keep">Cancel</button>
    {:else}
      {#each [1, 2] as const as n (n)}
        <button data-save={n} disabled={!canSave(editor)} onclick={() => store(n)}>{saved === n ? 'Saved' : `Preset ${n}`}</button>
      {/each}
      <button class="back" data-act="back" disabled={!canStepBack()} onclick={stepBack}>
        <svg viewBox="0 0 24 24" width="16" height="16" aria-hidden="true"><path d="M9 4L3 10l6 6M4 10h10a5.5 5.5 0 0 1 0 11H9" fill="none" stroke="currentColor" stroke-width="3" /></svg>Undo
      </button>
    {/if}
  </div>
  <b>Examples</b>
  <div class="exs" role="group" aria-label="Examples">
    {#each module().examples as x, n (x.name)}
      <button data-ex={n} aria-pressed={isExample(n)} onclick={() => load({ from: 'example', n })}>{x.name}</button>
    {/each}
  </div>
</div>
