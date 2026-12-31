<script lang="ts">
  import ModuleBand from './ModuleBand.svelte';
  import { enclosureStyle, tornClip } from './drawing.ts';
  import { useModule } from '../lib/model.ts';
  import { MODULE_IDS, MODULES } from '../modules/index.ts';
  import type { ModuleId } from '../modules/types.ts';
  import { editor } from './state.svelte.ts';

  let { close }: { close: () => void } = $props();
  const PLACE = ['upper', 'middle', 'lower'];                // of the module switch
  let dialog: HTMLDialogElement;
  $effect(() => dialog.showModal());
  const where = (id: ModuleId) => editor.setup.modules.flatMap((m, i) => (m === id ? [PLACE[i]] : []));
  const intro = (about: string) => about.split('. ').slice(0, 2).join('. ').replace(/\.?$/, '.');
  function use(id: ModuleId) {
    useModule(editor, editor.slot, id);
    dialog.close();
  }
</script>

<!-- a click on the backdrop closes it, like Escape -->
<!-- svelte-ignore a11y_click_events_have_key_events, a11y_no_noninteractive_element_interactions -->
<dialog bind:this={dialog} aria-label="Choose a module" onclose={close} onclick={(e) => e.target === dialog && dialog.close()}>
  <div class="dh"><h2>Module for the {PLACE[editor.slot]} position</h2><button class="btn" onclick={() => dialog.close()}>Cancel</button></div>
  {#if editor.link !== 'none'}<p class="note" style="margin:0 20px">Restart the pedal to use the new module. Presets are kept.</p>{/if}
  <div class="cards">
    {#each MODULE_IDS as id, n (id)}
      {const m = $derived(MODULES[id])}
      <button class="card mc" data-use={id} data-cur={editor.setup.modules[editor.slot] === id ? 1 : 0} style={enclosureStyle(m.colours)} onclick={() => use(id)}>
        <ModuleBand {m} />
        <span class="paper" style:clip-path={tornClip(3, 20 + n, 0, true)}>
          <b>{m.type}{where(id).length ? `, in the ${where(id).join(' and ')} position` : ''}</b>
          <span>{intro(m.about)}</span>
          <span>Footswitch 1: {m.feet[0].tap?.toLowerCase() ?? 'no function'}</span>
        </span>
      </button>
    {/each}
  </div>
</dialog>
