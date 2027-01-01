<script lang="ts">
  // The guided update. All steps stay visible from the first to the last; nothing happens to
  // the pedal before the first answer.
  import { untrack } from 'svelte';
  import * as firmware from '../lib/firmware.ts';
  import { num } from '../lib/format.ts';
  import { editor, saveBackup, startUpdate, updateDone } from './state.svelte.ts';
  import Warning from './WarningSign.svelte';

  const { image, title, onclose }: { image: { data: ArrayBuffer; name: string }; title: string; onclose: () => void } = $props();

  // If this browser was allowed to update the pedal before, the update finds it by itself;
  // only otherwise the player has to choose it (a rule of the browser).
  const ALLOWED = 'nitrotron3-update-allowed', FIRST_MS = 5000, AGAIN_MS = 15000;
  const connected = $derived(editor.link === 'connected'), restarting = $derived(editor.link === 'restarting');
  const startedConnected = untrack(() => editor.link === 'connected');
  let asks = $state(!localStorage.getItem(ALLOWED));

  type Step = 'backup' | 'mode' | 'choose' | 'install' | 'done';
  const NAMES: Record<Step, string> = { backup: 'Backup', mode: 'Update mode', choose: 'Choose pedal', install: 'Install', done: 'Done' };
  let step = $state<Step>(startedConnected ? 'backup' : 'mode');
  const steps = $derived<Step[]>([startedConnected ? 'backup' : 'mode', ...(asks ? ['choose' as const] : []), 'install', 'done']);
  const at = $derived(steps.indexOf(step));
  let ready = $state(false), progress = $state(0), problem = $state(''), saved = $state(''), cancelled = $state(false), watching = 0;

  /** From here on the pedal is silent until the update is done. */
  function begin(save: boolean) {
    if (save) saved = saveBackup();
    startUpdate();
    next();
  }
  function next() {
    step = asks ? 'choose' : 'install';
    watch();
  }
  /** The pedal needs a few seconds to get into update mode. */
  async function watch() {
    const mine = ++watching, until = Date.now() + (asks ? FIRST_MS : AGAIN_MS);
    for (;;) {
      const known = await firmware.knownBootloader();
      if (mine !== watching) return;
      if (known) return write(known);
      if (step !== 'mode' && Date.now() > until) break;
      await new Promise((r) => setTimeout(r, 250));
    }
    asks = ready = true;
    step = 'choose';
  }
  async function choose() {
    watching++;
    try {
      const d = (await firmware.knownBootloader()) ?? (await firmware.askBootloader());
      if (d) await write(d);
    } catch (e) { problem = (e as Error).message; }
  }
  async function write(d: unknown) {
    step = 'install';
    problem = '';
    progress = 0;
    editor.link = 'updating';
    try {
      await firmware.flash(d, image.data, (p) => (progress = p));
    } catch (e) {
      problem = (e as Error).message;
      return;
    }
    localStorage.setItem(ALLOWED, '1');
    updateDone(startedConnected);
    while (restarting) await new Promise((r) => setTimeout(r, 100));
    step = 'done';
  }
  function cancel() {
    watching++;
    // the pedal stays in update mode until it is switched off
    const silent = step !== 'backup' && step !== 'mode';
    updateDone(false);
    if (silent) cancelled = true;
    else onclose();
  }
  $effect(() => {
    if (untrack(() => step) === 'mode') untrack(watch); // both footswitches may be held already
    return () => { watching++; };
  });
</script>

<h2>{title}</h2>
{#if cancelled}
  <section data-step="cancelled">
    <h3>Update cancelled</h3>
    <p>Switch the pedal off and on to play again.</p>
    <div class="row"><button class="btn main" data-act="close" onclick={onclose}>Close</button></div>
  </section>
{:else}
  <ol class="steps" style:--n={steps.length}>
    {#each steps as s, i (s)}
      <li class={{ past: i < at || step === 'done' }} aria-current={i === at ? 'step' : undefined}><b>{i + 1}</b><span>{NAMES[s]}</span></li>
    {/each}
  </ol>
  <section data-step={step}>
    {#if step === 'backup'}
      <h3>Save a backup first?</h3>
      <p>One file with your modules, settings and presets.</p>
      <div class="row">
        <button class="btn main" data-act="with-backup" onclick={() => begin(true)}>Save backup and update</button>
        <button class="btn" data-act="without-backup" onclick={() => begin(false)}>Update without backup</button>
        <button class="btn" data-act="cancel" onclick={cancel}>Cancel</button>
      </div>
    {:else if step === 'mode'}
      <h3>Start update mode on the pedal</h3>
      <ul>
        <li>Connect the pedal to the computer with the USB cable and switch it on.</li>
        <li>Hold both footswitches for 2 seconds. Both LEDs flash alternately, then go out.</li>
      </ul>
      <p class="note">New pedal? If the Daisy bootloader is installed, it is in update mode as soon as it is switched on: click "Next". If not, <a href="https://github.com/tronstoner/NitroTron3/blob/main/INSTALL.md" target="_blank" rel="noopener">install the bootloader first</a>.</p>
      <div class="row"><button class="btn main" data-act="next" onclick={next}>Next</button><button class="btn" data-act="cancel" onclick={cancel}>Cancel</button></div>
    {:else if step === 'choose'}
      <h3>Choose your pedal</h3>
      {#if saved}<p>Backup saved as {saved}.</p>{/if}
      <p>Click "Choose pedal". The browser opens a small window: click the entry in it, then "Connect".</p>
      <div class="row">
        <button class="btn main" data-act="choose" disabled={!ready} onclick={choose}>{ready ? 'Choose pedal' : 'Pedal is getting ready'}</button>
        <button class="btn" data-act="cancel" onclick={cancel}>Cancel</button>
      </div>
      {#if problem}<p class="wait"><Warning /><span>{problem}</span></p>{/if}
      <p class="note">No entry in the window? On Windows, the pedal needs the WinUSB driver once: install it with <a href="https://zadig.akeo.ie/" target="_blank" rel="noopener">Zadig</a>.</p>
    {:else if step === 'install' && problem}
      <h3>The update stopped</h3>
      <p class="wait"><Warning /><span>{problem}</span></p>
      <div class="row"><button class="btn main" data-act="again" onclick={choose}>Try again</button><button class="btn" data-act="cancel" onclick={cancel}>Cancel</button></div>
    {:else if step === 'install'}
      <h3>Installing</h3>
      {#if saved}<p>Backup saved as {saved}.</p>{/if}
      <p>Do not unplug the USB cable.</p>
      <div class="prog" role="progressbar" aria-label="Update" aria-valuemin="0" aria-valuemax="100" aria-valuenow={Math.round(progress * 100)}><i style:width="{progress * 100}%"></i></div>
      <p>{restarting ? 'The pedal restarts.' : progress ? `${num(progress * 100)} %` : 'The pedal is getting ready.'}</p>
    {:else}
      <h3>{image.name} is installed</h3>
      <p>{connected ? 'The pedal is connected and ready to play.' : 'The pedal is ready to play. To use it with the editor, click "Connect" at the top.'}</p>
      <div class="row"><button class="btn main" data-act="close" onclick={onclose}>Finish</button></div>
    {/if}
  </section>
{/if}

<style>
  .steps { list-style: none; display: grid; grid-template-columns: repeat(var(--n), 1fr); gap: 6px; margin: 18px 0 0; padding: 0; }
  .steps li { display: flex; align-items: baseline; gap: 9px; padding: 9px 12px; background: var(--card); color: #767676; }
  .steps b { font: 400 22px/1 var(--fat); }
  .steps .past { color: var(--ink); box-shadow: inset 0 -5px 0 var(--ink); }
  .steps [aria-current] { background: var(--ink); color: #fff; }
  section { box-shadow: inset 0 0 0 2px var(--ink); padding: 20px 22px 12px; margin: 6px 0 0; min-height: 236px; box-sizing: border-box; }
  h3 { margin-top: 0; }
  ul { margin: 0 0 14px; padding-left: 20px; }
  .row { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; margin: 18px 0 14px; }
  .prog { height: 26px; box-shadow: inset 0 0 0 2px var(--ink); margin: 0 0 8px; }
  .prog i { display: block; height: 100%; background: var(--ink); }
  @media (max-width: 760px) {
    .steps li { flex-direction: column; gap: 3px; padding: 8px; font-size: 13px; }
    section { padding: 16px 14px 8px; }
  }
</style>
