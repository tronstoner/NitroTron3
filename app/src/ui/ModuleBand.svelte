<!-- A module as on the pedal: a piece of the enclosure with the torn band, icon and name. The parent sets the size. -->
<script lang="ts">
  import type { Snippet } from 'svelte';
  import type { Module } from '../modules/types.ts';
  import ModuleIcon from './ModuleIcon.svelte';
  import { tornClip } from './drawing.ts';

  let { m, name = m.name, children }: { m: Module; name?: string; children?: Snippet } = $props();
</script>

<span class="band" style:--band={m.colours.band} style:--text={m.colours.bandText}>
  <i style:background="var(--ink)" style:clip-path={tornClip(5, 60)}></i>
  <i style:background="var(--band)" style:clip-path={tornClip(4, 61, 3)}></i>
  <ModuleIcon {m} /><span class="nm">{name}</span>{@render children?.()}
</span>

<style>
  .band { position: relative; display: flex; align-items: center; gap: 12px; padding: 0 12px; height: var(--band-height, 40px); color: var(--text); width: 100%; }
  .band > i { position: absolute; inset: 0; }
  .band > :global(:not(i)) { position: relative; }
  .band :global(.ic) { flex: none; width: calc(var(--band-height, 40px) * 0.95); height: calc(var(--band-height, 40px) * 0.7); fill: var(--text); }
  .nm { margin-right: auto; font: 400 calc(var(--band-height, 40px) * 0.68)/1 var(--fat); text-transform: uppercase; letter-spacing: 0.5px; transform: scaleX(1.12); transform-origin: left; white-space: nowrap; }
</style>
