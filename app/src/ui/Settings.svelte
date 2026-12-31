<script lang="ts">
  import Warning from './WarningSign.svelte';
  import { decibel } from '../lib/format.ts';
  import { instrumentWaits, SENSITIVITY_MAX } from '../lib/model.ts';
  import { MODULE_IDS, MODULES } from '../modules/index.ts';
  import { editor } from './state.svelte.ts';

  const setup = $derived(editor.setup);
  const rows = [
    { id: 'all' as const, name: 'All modules', text: 'Moves all of the settings below together.' },
    ...MODULE_IDS.map((id) => ({ id, name: MODULES[id].name, text: MODULES[id].detects })),
  ];
</script>

<div class="set">
  <h2>Settings</h2>
  <h3>Instrument</h3>
  <p>Pitch tracking, envelope and filter ranges of Bordun and Schism.</p>
  <div class="seg" role="group" aria-label="Instrument">
    {#each [['bass', 'Bass'], ['guitar', 'Guitar']] as const as [id, label] (id)}
      <button data-inst={id} aria-pressed={setup.instrument === id} disabled={editor.link === 'restarting'} onclick={() => (setup.instrument = id)}>{label}</button>
    {/each}
  </div>
  {#if instrumentWaits(editor)}
    <p class="wait" style="margin-top:12px"><Warning /><span>The pedal still runs on {editor.running.instrument} until you restart it.</span></p>
  {/if}
  <h3>Input sensitivity</h3>
  <p>To the right, a module reacts to softer playing. To the left, it ignores more noise. Only the detection changes, not the volume.</p>
  {#each rows as r (r.id)}
    <label class={['sens', { all: r.id === 'all' }]}>
      <span><b>{r.name}</b>{r.text}</span>
      <input type="range" min={-SENSITIVITY_MAX} max={SENSITIVITY_MAX} step="1" data-sens={r.id} bind:value={setup.sensitivity[r.id]} aria-label="{r.name}, sensitivity" aria-valuetext={decibel(setup.sensitivity[r.id])} />
      <output>{decibel(setup.sensitivity[r.id])}</output>
    </label>
  {/each}
</div>
