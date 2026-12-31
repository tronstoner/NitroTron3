// Shows the built editor on this computer: deno task serve (or `task editor` in the repo root).
// /editor.html is the address the mockup had; it leads to the editor with the simulated pedal.
const root = new URL('../docs/editor/', import.meta.url).pathname;
const TYPES: Record<string, string> = { html: 'text/html; charset=utf-8', js: 'text/javascript', css: 'text/css' };
Deno.serve({ port: 8791, hostname: '127.0.0.1' }, async (r) => {
  const { pathname } = new URL(r.url);
  if (pathname === '/editor.html') return Response.redirect(new URL('/?pedal=simulated', r.url), 302);
  try {
    const file = pathname === '/' ? 'index.html' : pathname.slice(1);
    return new Response(await Deno.readFile(root + file), {
      headers: { 'content-type': TYPES[file.split('.').pop()!] ?? 'application/octet-stream', 'cache-control': 'no-store' },
    });
  } catch {
    return new Response('Not found', { status: 404 });
  }
});
