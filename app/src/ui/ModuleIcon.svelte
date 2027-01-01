<script lang="ts">
  import type { Module } from '../modules/types.ts';
  let { m }: { m: Module } = $props();
</script>

<svg class="ic" viewBox="0 0 80 68" aria-hidden="true">{@html m.icon}</svg>
