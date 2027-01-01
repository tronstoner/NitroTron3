<script lang="ts">
  import Controls from './Controls.svelte';
  import ModulePicker from './ModulePicker.svelte';
  import ModuleSlots from './ModuleSlots.svelte';
  import Pedal from './Pedal.svelte';
  import Sounds from './Sounds.svelte';
  import Warning from './WarningSign.svelte';
  import { nameOf, restartWaits, waits } from '../lib/model.ts';
  import { MODULES } from '../modules/index.ts';
  import { editor, module, undo } from './state.svelte.ts';

  let picking = $state(false), about = $state(false);
  const m = $derived(module());
  const twice = $derived(editor.setup.modules.filter((id) => id === m.id).length > 1);
</script>

<div class="cols">
  <ModuleSlots pick={() => (picking = true)} />
  <div class="left">
    <div class="pedal"><Pedal /></div>
    <Sounds />
  </div>
  <div class="about">
    <div class="top">
      <h2>{nameOf(editor, editor.slot)}</h2>
      <button class="link" aria-expanded={about} onclick={() => (about = !about)}>{about ? 'Hide description' : 'Description'}</button>
    </div>
    {#if about}<p>{m.about}</p>{/if}
    {#if twice}<p class="note">{m.name} is loaded more than once, with separate presets.{['sprawl', 'mnemonic', 'vestige'].includes(m.id) ? ' Loops and delay tails are shared.' : ''}</p>{/if}
    {#if waits(editor, editor.slot)}
      <p class="wait"><Warning /><span>Restart the pedal to use {nameOf(editor, editor.slot)}. Until then, {MODULES[editor.running.modules[editor.slot]].name} plays in this position.</span><button class="btn" data-act="undo" onclick={undo}>Undo changes</button></p>
    {:else if restartWaits(editor)}
      <p class="wait"><Warning /><span>Other changes wait for a restart of the pedal.</span><button class="btn" data-act="undo" onclick={undo}>Undo changes</button></p>
    {/if}
    <Controls />
  </div>
</div>
{#if picking}<ModulePicker close={() => (picking = false)} />{/if}
