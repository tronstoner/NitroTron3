// Shows the built editor on this computer: deno task serve (or `task editor` in the repo root).
// /editor.html leads to the editor with a virtual pedal (virtual.ts). Its flash memory is in
// build-host/; delete the file for a new pedal.
import { VirtualPedal } from './virtual.ts';

const root = new URL('../docs/editor/', import.meta.url).pathname;
const TYPES: Record<string, string> = {
  html: 'text/html; charset=utf-8',
  js: 'text/javascript',
  css: 'text/css',
  json: 'application/json',
  pdf: 'application/pdf',
};
const pedal = await VirtualPedal.create(new URL('../build-host/pedal-flash.bin', import.meta.url).pathname);
pedal.hand('input 0.05'); // somebody plays, so the meter has something to show
Deno.serve({ port: 8791, hostname: '127.0.0.1' }, async (r) => {
  const { pathname } = new URL(r.url);
  if (pathname === '/pedal') return pedal.connect(r);
  if (pathname === '/editor.html') return Response.redirect(new URL('/?pedal=virtual', r.url), 302);
  try {
    const file = pathname === '/' ? 'index.html' : pathname.slice(1);
    return new Response(await Deno.readFile((file.startsWith('manual/') ? root + '../' : root) + file), {
      headers: { 'content-type': TYPES[file.split('.').pop()!] ?? 'application/octet-stream', 'cache-control': 'no-store' },
    });
  } catch {
    return new Response('Not found', { status: 404 });
  }
});
