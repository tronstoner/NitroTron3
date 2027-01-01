<script lang="ts">
  import EditorPage from './EditorPage.svelte';
  import Firmware from './Firmware.svelte';
  import Settings from './Settings.svelte';
  import Warning from './WarningSign.svelte';
  import { restartWaits } from '../lib/model.ts';
  import { canConnect, connect, connectKnown, disconnect, editor, isVirtual, restart, show, view } from './state.svelte.ts';

  const PAGES = [['editor', 'Editor'], ['settings', 'Settings'], ['firmware', 'Firmware and backup']] as const;
  const fromAddress = () => show(PAGES.find(([p]) => '#' + p === location.hash)?.[0] ?? 'editor');
  fromAddress();
  connectKnown();
  const STATE = $derived({
    none: 'No pedal connected', connecting: 'Connecting', connected: isVirtual ? 'Virtual pedal connected' : 'Pedal connected', restarting: 'Pedal restarts', updating: 'Pedal in update mode',
  }[editor.link]);
  const waiting = $derived(restartWaits(editor) && editor.link === 'connected');
</script>

<svelte:window onhashchange={fromAddress} />
<div class="sheet">
  <header>
    <h1>NITROTRON3</h1>
    <nav style:visibility={editor.link === 'updating' ? 'hidden' : undefined}>
      {#each PAGES as [page, label] (page)}
        <a href="#{page}" aria-current={view.page === page ? 'page' : undefined}>{label}</a>
      {/each}
      <!-- docs/manual/ is published next to docs/editor/ -->
      <a href="../manual/USER_MANUAL.pdf" target="_blank" rel="noopener" data-act="manual">Manual</a>
    </nav>
    <div class="conn">
      <i class={{ on: editor.link !== 'none' }}></i>
      <span>{STATE}</span>
      {#if editor.link === 'connected'}
        <button class="link" data-act="disconnect" onclick={disconnect}>Disconnect</button>
        <button class={['btn', { go: waiting }]} disabled={!waiting} data-act="restart" onclick={restart}>{#if waiting}<Warning />{/if}Restart pedal</button>
      {:else if editor.link === 'none' && canConnect}
        <button class="btn main" data-act="connect" onclick={connect}>Connect</button>
      {/if}
    </div>
  </header>
  {#if view.message}<p class="wait"><Warning /><span>{view.message}</span></p>{/if}
  {#if editor.link === 'connected' && view.mismatch}<p class="wait"><Warning /><span>The pedal and this editor have different versions, so some controls may be described wrongly. Update the pedal and reload this page.</span></p>{/if}
  <main>
    {#if view.page === 'settings'}<Settings />{:else if view.page === 'firmware'}<Firmware />{:else}<EditorPage />{/if}
  </main>
  <footer>
    NitroTron3 is a project of <a href="https://nitromahalia.net" target="_blank" rel="noopener">Nitro Mahalia</a>.
    <a href="https://github.com/tronstoner/NitroTron3" target="_blank" rel="noopener">Source code on GitHub</a>, license GPL v3.
    <a href="https://github.com/tronstoner/NitroTron3/issues" target="_blank" rel="noopener">Report a problem</a>.
    Updates use <a href="https://github.com/devanlai/webdfu" target="_blank" rel="noopener">webdfu</a>.
  </footer>
</div>
