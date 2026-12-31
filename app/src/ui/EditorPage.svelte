<script lang="ts">
  import Controls from './Controls.svelte';
  import ModulePicker from './ModulePicker.svelte';
  import ModuleSlots from './ModuleSlots.svelte';
  import Pedal from './Pedal.svelte';
  import Sounds from './Sounds.svelte';
  import Warning from './WarningSign.svelte';
  import { nameOf, waits } from '../lib/model.ts';
  import { MODULES } from '../modules/index.ts';
  import { editor, module } from './state.svelte.ts';

  let picking = $state(false), about = $state(false);
  const m = $derived(module());
  const twice = $derived(editor.setup.modules.filter((id) => id === m.id).length > 1);
</script>

<div class="cols">
  <ModuleSlots pick={() => (picking = true)} />
  <div class="pedal"><Pedal /></div>
  <div class="about">
    <div class="top">
      <h2>{nameOf(editor, editor.slot)}</h2>
      <button class="link" aria-expanded={about} onclick={() => (about = !about)}>{about ? 'Hide description' : 'Description'}</button>
    </div>
    {#if about}<p>{m.about}</p>{/if}
    {#if twice}<p class="note">{m.name} is on more than one position. Each has its own sounds{['sprawl', 'mnemonic', 'vestige'].includes(m.id) ? '; loops and delay tails are shared' : ''}.</p>{/if}
    {#if waits(editor, editor.slot)}
      <p class="wait"><Warning /><span>{nameOf(editor, editor.slot)} is not running yet. The pedal still plays {MODULES[editor.running.modules[editor.slot]].name} here until you restart it.</span></p>
    {/if}
    <Sounds />
    <Controls />
  </div>
</div>
{#if picking}<ModulePicker close={() => (picking = false)} />{/if}
