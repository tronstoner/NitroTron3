<script lang="ts">
  import { type BackupFile, fileName, fromFile, presetCount, toFile } from '../lib/backup.ts';
  import * as firmware from '../lib/firmware.ts';
  import { count, date, dateTime, num } from '../lib/format.ts';
  import { editor, isVirtual, pedal, startUpdate, updateDone, view } from './state.svelte.ts';
  import Warning from './WarningSign.svelte';

  const connected = $derived(editor.link === 'connected');

  // ---- firmware ----
  let list = $state<firmware.Release[] | null>(null), problem = $state(''), done = $state('');
  let chosen = $state<{ data: ArrayBuffer; name: string } | null>(null);
  let step = $state<'' | 'backup' | 'mode' | 'choose' | 'writing'>(''), progress = $state(0);
  const newest = $derived(list?.[0]), upToDate = $derived(connected && !!newest && view.version === newest.version);
  firmware.releases().then((r) => (list = r)).catch((e) => { list = []; problem = e.message; });

  async function begin(get: () => Promise<{ data: ArrayBuffer; name: string }>) {
    problem = done = '';
    try {
      const f = await get(), bad = firmware.problemWith(f.data);
      if (bad) throw new Error(bad);
      chosen = f;
      said = '';
      progress = 0;
      if (connected) step = 'backup';
      else toUpdateMode();
    } catch (e) { problem = (e as Error).message; }
  }
  /** Only after the player's click: from here on the pedal is silent until the update is done. */
  function toUpdateMode(save = false) {
    if (save && connected) saveBackup();
    if (connected) {
      startUpdate();
      step = 'choose';
    } else step = 'mode';
    watch();
  }
  // A pedal chosen in an earlier update needs no question: it goes on by itself.
  let watching = 0;
  async function watch() {
    const mine = ++watching;
    while (mine === watching && (step === 'mode' || step === 'choose')) {
      const known = await firmware.knownBootloader();
      if (known && mine === watching) return write(known);
      await new Promise((r) => setTimeout(r, 500));
    }
  }
  const newestImage = async () => ({ data: await firmware.download(newest!), name: newest!.version });
  async function fromDisk(e: Event & { currentTarget: HTMLInputElement }) {
    const f = e.currentTarget.files?.[0];
    e.currentTarget.value = '';
    if (f) await begin(async () => ({ data: await f.arrayBuffer(), name: f.name }));
  }
  async function choose() {
    problem = '';
    try {
      const d = await firmware.askBootloader();
      if (d) await write(d);
    } catch (e) { problem = (e as Error).message; }
  }
  async function write(d: unknown) {
    if (step === 'writing' || !chosen) return;
    step = 'writing';
    try {
      await firmware.flash(d, chosen.data, (p) => (progress = p));
      done = `${chosen.name} is installed. The pedal restarts and is then ready to play.`;
      step = '';
      chosen = null;
      updateDone();
    } catch (e) {
      problem = (e as Error).message;
      step = 'choose';
    }
  }
  function cancel() {
    // the pedal stays in update mode until it is switched off
    if (step !== 'backup' && (editor.link === 'updating' || step === 'choose')) done = 'Update cancelled. Switch the pedal off and on to play again.';
    step = problem = '';
    chosen = null;
    updateDone();
  }

  // ---- backup ----
  let restoring = $state<BackupFile | null>(null), busy = $state(false), said = $state(''), refused = $state('');
  function saveBackup() {
    const now = new Date(), a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([toFile(pedal()!.backup(), view.version, now)], { type: 'application/json' }));
    a.download = fileName(now);
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 1000);
    said = `Backup saved as ${a.download}.`;
  }
  async function openBackup(e: Event & { currentTarget: HTMLInputElement }) {
    const f = e.currentTarget.files?.[0];
    e.currentTarget.value = '';
    said = refused = '';
    restoring = null;
    if (!f) return;
    try { restoring = fromFile(await f.text()); } catch (x) { refused = (x as Error).message; }
  }
  async function restore() {
    const b = restoring;
    if (!b) return;
    busy = true;
    try {
      await pedal()!.restore({ setup: b.setup, sounds: b.sounds });
      said = 'The backup is on the pedal.';
      restoring = null;
    } catch (x) { refused = (x as Error).message; }
    busy = false;
  }
</script>

<div class="set">
  <h2>Firmware and backup</h2>
  <h3>Firmware</h3>
  <dl>
    <dt>Installed</dt><dd>{connected ? view.version : 'Connect the pedal to see its version.'}</dd>
    <dt>Newest</dt><dd>{list === null ? '' : newest ? `${newest.version}, ${date(new Date(newest.date))}` : 'No version released yet.'}</dd>
  </dl>
  {#if newest?.changes.length}<ul>{#each newest.changes as c (c)}<li>{c}</li>{/each}</ul>{/if}
  {#if isVirtual}
    <p class="note">The virtual pedal cannot be updated.</p>
  {:else if !firmware.updateSupported()}
    <p>Updates require Chrome, Edge or Opera on a computer.</p>
  {:else if step === ''}
    <p>Presets and settings stay on the pedal during an update.</p>
    <div class="row">
      <button class="btn main" data-act="update" disabled={!newest || upToDate} onclick={() => begin(newestImage)}>{upToDate ? 'Up to date' : 'Update'}</button>
      <label class="btn">Install from file<input type="file" accept=".bin" data-file="firmware" onchange={fromDisk} /></label>
    </div>
  {:else if step === 'backup'}
    <h4>Step 1 of 3: Backup</h4>
    <p><b>Save a backup first?</b> One file with your modules, settings and presets.</p>
    <div class="row">
      <button class="btn main" data-act="with-backup" onclick={() => toUpdateMode(true)}>Save backup and update</button>
      <button class="btn" data-act="without-backup" onclick={() => toUpdateMode()}>Update without backup</button>
      <button class="btn" data-act="cancel" onclick={cancel}>Cancel</button>
    </div>
  {:else if step === 'mode'}
    <h4>Step 1 of 3: Start update mode</h4>
    <ol>
      <li>Connect the pedal to the computer with the USB cable and switch it on.</li>
      <li>Hold both footswitches for 2 seconds. Both LEDs flash alternately, then go out.</li>
      <li>Click "Next".</li>
    </ol>
    <div class="row"><button class="btn main" data-act="next" onclick={() => (step = 'choose')}>Next</button><button class="btn" data-act="cancel" onclick={cancel}>Cancel</button></div>
  {:else if step === 'choose'}
    <h4>Step 2 of 3: Choose the pedal</h4>
    {#if said}<p>{said}</p>{/if}
    <ol>
      <li>Click "Choose pedal". The browser opens a small window.</li>
      <li>Click the entry in this window, then "Connect".</li>
    </ol>
    <div class="row"><button class="btn main" data-act="choose" onclick={choose}>Choose pedal</button><button class="btn" data-act="cancel" onclick={cancel}>Cancel</button></div>
    <p class="note">No entry in the window? Wait a few seconds and try again. On Windows, the pedal needs the WinUSB driver once: install it with <a href="https://zadig.akeo.ie/" target="_blank" rel="noopener">Zadig</a>.</p>
  {:else}
    <h4>Step 3 of 3: Install</h4>
    <p>Wait until the pedal has restarted. Do not unplug the USB cable.</p>
    <div class="prog" role="progressbar" aria-label="Update" aria-valuemin="0" aria-valuemax="100" aria-valuenow={Math.round(progress * 100)}><i style:width="{progress * 100}%"></i></div>
    <p>{num(progress * 100)} %</p>
  {/if}
  {#if done}<p>{done}</p>{/if}
  {#if problem}<p class="wait"><Warning /><span>{problem}</span></p>{/if}

  {#if step === ''}
  <h3>Backup</h3>
  <p>One file with the modules, all settings and all presets.</p>
  <div class="row">
    <button class="btn" data-act="backup" disabled={!connected} onclick={saveBackup}>Save backup</button>
    <label class={['btn', { off: !connected || busy }]}>Restore from file<input type="file" accept=".json" data-file="backup" disabled={!connected || busy} onchange={openBackup} /></label>
    {#if !connected}<span class="note">Connect the pedal first.</span>{/if}
  </div>
  {#if restoring}
    <p class="wait"><Warning /><span>Replace everything on the pedal with the backup from {dateTime(new Date(restoring.saved))} ({count(presetCount(restoring), 'preset')})?</span></p>
    <div class="row"><button class="btn main" data-act="restore" disabled={busy || !connected} onclick={restore}>{busy ? 'Restoring' : 'Replace'}</button><button class="btn" disabled={busy} onclick={() => (restoring = null)}>Cancel</button></div>
  {/if}
  {#if said}<p>{said}</p>{/if}
  {#if refused}<p class="wait"><Warning /><span>{refused}</span></p>{/if}
  {/if}
</div>

<style>
  h4 { margin: 0 0 8px; font-size: 16px; }
  dl { display: grid; grid-template-columns: 90px 1fr; gap: 4px 10px; margin: 0 0 14px; }
  dt { color: #555; }
  dd { margin: 0; }
  ul, ol { margin: 0 0 14px; padding-left: 20px; max-width: 66ch; }
  .row { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; margin: 0 0 14px; }
  .prog { height: 22px; box-shadow: inset 0 0 0 2px var(--ink); margin: 0 0 8px; max-width: 560px; }
  .prog i { display: block; height: 100%; background: var(--ink); }
  label.btn { position: relative; }
  label.btn:focus-within { outline: 3px solid var(--red); outline-offset: 2px; }
  label.off, label.off:hover { color: #777; background: #fff; box-shadow: inset 0 0 0 2px #bbb; cursor: default; }
  input[type='file'] { position: absolute; inset: 0; width: 100%; opacity: 0; cursor: inherit; }
</style>
