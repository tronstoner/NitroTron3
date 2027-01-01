<!-- The three loaded modules, stacked like the positions of the module switch: the dot shows which one is on. -->
<script lang="ts">
  import ModuleBand from './ModuleBand.svelte';
  import { enclosureStyle } from './drawing.ts';
  import { nameOf, waits } from '../lib/model.ts';
  import { MODULES } from '../modules/index.ts';
  import { POSITIONS } from './positions.ts';
  import { editor, setSwitch } from './state.svelte.ts';

  let { pick }: { pick: () => void } = $props();
  function choose(i: number) {
    if (i !== editor.slot) setSwitch(2, i);
    else if (editor.link !== 'restarting') pick();
  }
</script>

<div class="slots" role="group" aria-label="Module switch">
  <div class="track" aria-hidden="true"><i style:top="calc({editor.slot} * (100% - 20px) / 2)"></i></div>
  <div class="rows">
    {#each editor.setup.modules as id, i (i)}
      <button class="mc" data-slot={i} aria-pressed={i === editor.slot} aria-label="{POSITIONS[i]}: {nameOf(editor, i)}{i === editor.slot ? ', change' : ''}"
        style={enclosureStyle(MODULES[id].colours)} onclick={() => choose(i)}>
        <ModuleBand m={MODULES[id]} name={nameOf(editor, i)}>
          {#if waits(editor, i)}<small>needs restart</small>{/if}
          {#if i === editor.slot}<span class="chg">Change</span>{/if}
        </ModuleBand>
      </button>
    {/each}
  </div>
</div>
