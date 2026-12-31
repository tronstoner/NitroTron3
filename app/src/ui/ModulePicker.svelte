<script lang="ts">
  import ModuleIcon from './ModuleIcon.svelte';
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
  {#if editor.link !== 'none'}<p class="note" style="margin:0 20px">The new module runs after a restart, which you start yourself. Presets are kept.</p>{/if}
  <div class="cards">
    {#each MODULE_IDS as id (id)}
      {const m = $derived(MODULES[id])}
      <button class="card mc" data-use={id} data-cur={editor.setup.modules[editor.slot] === id ? 1 : 0} style:--b={m.colours.body} style:--i={m.colours.ink} onclick={() => use(id)}>
        <span class="t"><ModuleIcon {m} />{m.name}</span>
        <span>{m.type}{where(id).length ? `, in the ${where(id).join(' and ')} position` : ''}</span>
        <span>{intro(m.about)}</span>
        <span>FS1: {m.feet[0].tap?.toLowerCase() ?? 'no function'}</span>
      </button>
    {/each}
  </div>
</dialog>
