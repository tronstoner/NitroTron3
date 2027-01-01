import { defineConfig } from 'vite';
import { svelte } from '@sveltejs/vite-plugin-svelte';

// Published with docs/ by the Pages workflow: <site>/editor/. Relative paths, so it runs from any folder.
export default defineConfig({
  base: './',
  plugins: [svelte()],
  build: { outDir: '../docs/editor', emptyOutDir: true },
});
