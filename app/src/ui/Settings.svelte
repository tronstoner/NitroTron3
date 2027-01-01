<script lang="ts">
  import Warning from './WarningSign.svelte';
  import { decibel } from '../lib/format.ts';
  import { instrumentWaits, restartWaits, SENSITIVITY_MAX, waits } from '../lib/model.ts';
  import { MODULE_IDS, MODULES } from '../modules/index.ts';
  import { editor, module, setInstrument, setSensitivity, undo, view } from './state.svelte.ts';

  // the meter: the input against the detection threshold of the playing module, in dB
  const METER_MIN = -40, METER_MAX = 30;
  const place = (db: number) => (Math.min(1, Math.max(0, (db - METER_MIN) / (METER_MAX - METER_MIN))) * 100).toFixed(1);
  const playable = $derived(!waits(editor, editor.slot)), level = $derived(playable ? view.level : null);
  const setup = $derived(editor.setup);
  const rows = [
    { id: 'all' as const, name: 'All modules', text: 'Added to the setting of each module.' },
    ...MODULE_IDS.map((id) => ({ id, name: MODULES[id].name, text: MODULES[id].detects })),
  ];
</script>

<div class="set">
  <h2>Settings</h2>
  <h3>Instrument</h3>
  <p>Pitch tracking, envelope and filter ranges of Bordun and Schism.</p>
  <div class="seg" role="group" aria-label="Instrument">
    {#each [['bass', 'Bass'], ['guitar', 'Guitar']] as const as [id, label] (id)}
      <button data-inst={id} aria-pressed={setup.instrument === id} disabled={editor.link === 'restarting'} onclick={() => setInstrument(id)}>{label}</button>
    {/each}
  </div>
  {#if instrumentWaits(editor)}
    <p class="wait" style="margin-top:12px"><Warning /><span>Restart the pedal to switch to {setup.instrument}.</span><button class="btn" data-act="undo" onclick={undo}>Undo changes</button></p>
  {:else if restartWaits(editor)}
    <p class="wait" style="margin-top:12px"><Warning /><span>Changed modules wait for a restart of the pedal.</span><button class="btn" data-act="undo" onclick={undo}>Undo changes</button></p>
  {/if}
  <h3>Input sensitivity</h3>
  <p>Higher: reacts to softer playing. Lower: ignores more noise. The volume does not change.</p>
  {#if editor.link === 'connected'}
    <div class="meter">
      <span><b>Input</b>{!playable ? `${module().name} needs a restart first.` : level === null ? `${module().name} detects nothing in its present setting.` : level >= 0 ? `${module().name} detects your playing.` : `Too quiet for ${module().name}.`}</span>
      <div class="level" role="meter" aria-label="Input level" aria-valuemin={METER_MIN} aria-valuemax={METER_MAX} aria-valuenow={Math.round(level ?? METER_MIN)}>
        <i class={{ over: level !== null && level >= 0 }} style:width="{place(level ?? METER_MIN)}%"></i><u style:left="{place(0)}%"></u>
      </div>
    </div>
  {/if}
  {#each rows as r (r.id)}
    <label class={['sens', { all: r.id === 'all' }]}>
      <span><b>{r.name}</b>{r.text}</span>
      <input type="range" min={-SENSITIVITY_MAX} max={SENSITIVITY_MAX} step="1" data-sens={r.id} value={setup.sensitivity[r.id]} oninput={(e) => setSensitivity(r.id, Number(e.currentTarget.value))} aria-label="{r.name}, sensitivity" aria-valuetext={decibel(setup.sensitivity[r.id])} />
      <output>{decibel(setup.sensitivity[r.id])}</output>
    </label>
  {/each}
</div>

<style>
  .meter { display: grid; grid-template-columns: 1fr 320px; gap: 22px; align-items: center; padding: 4px 0 14px; }
  .meter b { display: block; font: 400 17px/1.25 var(--fat); letter-spacing: 0.3px; }
  .level { position: relative; height: 18px; box-shadow: inset 0 0 0 2px var(--ink); }
  .level i { position: absolute; left: 0; top: 0; bottom: 0; background: #aaa; }
  .level i.over { background: var(--ink); }
  .level u { position: absolute; top: -5px; bottom: -5px; width: 3px; margin-left: -1px; background: var(--red); }
  @media (max-width: 760px) { .meter { grid-template-columns: 1fr; gap: 6px; } }
</style>
