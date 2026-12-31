<script lang="ts">
  import EditorPage from './EditorPage.svelte';
  import Settings from './Settings.svelte';
  import Warning from './WarningSign.svelte';
  import { restartWaits } from '../lib/model.ts';
  import { editor, restart, simulated, view } from './state.svelte.ts';

  const PAGES = [['editor', 'Editor'], ['settings', 'Settings']] as const;
  const fromAddress = () => { view.page = location.hash === '#settings' ? 'settings' : 'editor'; };
  fromAddress();
  const waiting = $derived(restartWaits(editor) && editor.link === 'connected');
</script>

<svelte:window onhashchange={fromAddress} />
<div class="sheet">
  <header>
    <h1>NITROTRON3</h1>
    <nav>
      {#each PAGES as [page, label] (page)}
        <a href="#{page}" aria-current={view.page === page ? 'page' : undefined}>{label}</a>
      {/each}
    </nav>
    <div class="conn">
      <i class={{ on: editor.link !== 'none' }}></i>
      <span>{editor.link === 'restarting' ? 'Pedal restarts' : editor.link === 'connected' ? 'Pedal connected (simulated)' : 'No pedal connected'}</span>
      {#if simulated}
        <button class={['btn', { go: waiting }]} disabled={!waiting} data-act="restart" onclick={restart}>{#if waiting}<Warning />{/if}Restart pedal</button>
      {/if}
    </div>
  </header>
  <main>
    {#if view.page === 'settings'}<Settings />{:else}<EditorPage />{/if}
  </main>
</div>
