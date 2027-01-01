<script lang="ts">
  import { type BackupFile, fromFile, presetCount } from '../lib/backup.ts';
  import * as firmware from '../lib/firmware.ts';
  import { count, date, dateTime } from '../lib/format.ts';
  import { editor, forgetSteps, isVirtual, pedal, saveBackup, view } from './state.svelte.ts';
  import Update from './Update.svelte';
  import Warning from './WarningSign.svelte';

  const connected = $derived(editor.link === 'connected');

  // ---- firmware ----
  let list = $state<firmware.Release[] | null>(null), problem = $state(''), loading = $state(false);
  let update = $state.raw<{ image: { data: ArrayBuffer; name: string }; title: string } | null>(null);
  const newest = $derived(list?.[0]), upToDate = $derived(connected && !!newest && view.version === newest.version);
  firmware.releases().then((r) => (list = r)).catch((e) => { list = []; problem = e.message; });

  async function begin(title: string, name: string, get: () => Promise<ArrayBuffer>) {
    problem = '';
    loading = true;
    try {
      const data = await get(), bad = firmware.problemWith(data);
      if (bad) throw new Error(bad);
      said = refused = '';
      restoring = null;
      update = { image: { data, name }, title };
    } catch (e) { problem = (e as Error).message; }
    loading = false;
  }
  async function fromDisk(e: Event & { currentTarget: HTMLInputElement }) {
    const f = e.currentTarget.files?.[0];
    e.currentTarget.value = '';
    if (f) await begin(`Install ${f.name}`, f.name, () => f.arrayBuffer());
  }

  // ---- backup ----
  let restoring = $state<BackupFile | null>(null), busy = $state(false), said = $state(''), refused = $state('');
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
      forgetSteps();
      said = 'The backup is on the pedal.';
      restoring = null;
    } catch (x) { refused = (x as Error).message; }
    busy = false;
  }
</script>

<div class="set">
  {#if update}
    <Update {...update} onclose={() => (update = null)} />
  {:else}
    <h2>Firmware and backup</h2>
    <div class="two">
      <section>
        <h3>Firmware</h3>
        <dl>
          <dt>On the pedal</dt><dd>{connected ? view.version : 'No pedal connected'}</dd>
          <dt>Newest</dt><dd>{list === null ? '' : newest ? `${newest.version}, ${date(new Date(newest.date))}` : 'No version released yet'}</dd>
        </dl>
        {#if newest?.changes.length}<p><b>New in {newest.version}</b></p><ul>{#each newest.changes as c (c)}<li>{c}</li>{/each}</ul>{/if}
        {#if problem}<p class="wait"><Warning /><span>{problem}</span></p>{/if}
        {#if isVirtual}
          <p class="note">The virtual pedal cannot be updated.</p>
        {:else if !firmware.updateSupported()}
          <p class="note">Updates require Chrome, Edge or Opera on a computer.</p>
        {:else}
          <div class="row">
            <button class="btn main" data-act="update" disabled={!newest || upToDate || loading} onclick={() => begin(`Update to ${newest!.version}`, newest!.version, () => firmware.download(newest!))}>{upToDate ? 'Up to date' : 'Update'}</button>
            <label class={['btn', { off: loading }]}>Install from file<input type="file" accept=".bin" data-file="firmware" disabled={loading} onchange={fromDisk} /></label>
          </div>
          {#if !connected}<p class="note">Firmware 0.5 or a new pedal: click "Update" without connecting first.</p>{/if}
        {/if}
      </section>
      <section>
        <h3>Backup</h3>
        <p>One file with the modules, all settings and all presets.</p>
        {#if restoring}
          <p class="wait"><Warning /><span>Replace everything on the pedal with the backup from {dateTime(new Date(restoring.saved))} ({count(presetCount(restoring), 'preset')})?</span></p>
          <div class="row"><button class="btn main" data-act="restore" disabled={busy || !connected} onclick={restore}>{busy ? 'Restoring' : 'Replace'}</button><button class="btn" disabled={busy} onclick={() => (restoring = null)}>Cancel</button></div>
        {:else}
          {#if said}<p><b>{said}</b></p>{/if}
          {#if refused}<p class="wait"><Warning /><span>{refused}</span></p>{/if}
          <div class="row">
            <button class="btn main" data-act="backup" disabled={!connected} onclick={() => { refused = ''; said = `Backup saved as ${saveBackup()}.`; }}>Save backup</button>
            <label class={['btn', { off: !connected }]}>Restore from file<input type="file" accept=".json" data-file="backup" disabled={!connected} onchange={openBackup} /></label>
          </div>
          {#if !connected}<p class="note">Connect the pedal to save or restore a backup.</p>{/if}
        {/if}
      </section>
    </div>
  {/if}
</div>

<style>
  .two { display: grid; grid-template-columns: 1fr 1fr; gap: 16px; margin-top: 18px; }
  section { box-shadow: inset 0 0 0 2px var(--ink); padding: 20px 22px 8px; display: flex; flex-direction: column; min-width: 0; }
  h3 { margin-top: 0; }
  dl { display: grid; grid-template-columns: 96px minmax(0, 1fr); gap: 6px 12px; margin: 0 0 14px; }
  dt { color: #555; }
  dd { margin: 0; font-weight: 700; overflow-wrap: anywhere; }
  ul { margin: -8px 0 14px; padding-left: 20px; }
  .row { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; margin: auto 0 14px; padding-top: 4px; }
  label.btn { position: relative; }
  label.btn:focus-within { outline: 3px solid var(--red); outline-offset: 2px; }
  label.off, label.off:hover { color: #777; background: #fff; box-shadow: inset 0 0 0 2px #bbb; cursor: default; }
  input[type='file'] { position: absolute; inset: 0; width: 100%; opacity: 0; cursor: inherit; }
  @media (max-width: 760px) { .two { grid-template-columns: minmax(0, 1fr); } section { padding: 16px 14px 6px; } }
</style>
