// A headless Chrome to operate pages with: for browser.ts and the pictures of the manual (manual.ts).
const CHROME = Deno.env.get('CHROME') ?? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
export const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));

export async function startChrome() {
  const profile = await Deno.makeTempDir();
  const chrome = new Deno.Command(CHROME, {
    args: [
      '--headless=new',
      '--disable-gpu',
      '--disable-background-timer-throttling',
      '--disable-renderer-backgrounding',
      '--disable-backgrounding-occluded-windows',
      '--remote-debugging-port=0', // any free one, so that several can run at once
      `--user-data-dir=${profile}`,
      'about:blank',
    ],
    stdout: 'null',
    stderr: 'null',
  }).spawn();
  let target: { webSocketDebuggerUrl: string } | undefined;
  for (let i = 0; i < 600 && !target; i++) {
    await sleep(50);
    try {
      const port = (await Deno.readTextFile(`${profile}/DevToolsActivePort`)).split('\n')[0]; // Chrome writes it there
      target = (await (await fetch(`http://127.0.0.1:${port}/json`)).json()).find((x: { type: string }) => x.type === 'page');
    } catch { /* not up yet */ }
  }
  const ws = new WebSocket(target!.webSocketDebuggerUrl);
  await new Promise((r) => (ws.onopen = r));
  let id = 0;
  // deno-lint-ignore no-explicit-any
  const waiting: Record<number, (v: any) => void> = {}, errors: string[] = [];
  ws.onmessage = (e) => {
    const m = JSON.parse(e.data);
    if (m.id) waiting[m.id](m.result);
    else if (m.method === 'Runtime.exceptionThrown') errors.push(m.params.exceptionDetails.exception?.description ?? m.params.exceptionDetails.text);
    else if (m.method === 'Runtime.consoleAPICalled' && ['error', 'warning'].includes(m.params.type)) errors.push(JSON.stringify(m.params.args));
  };
  // deno-lint-ignore no-explicit-any
  const cmd = (method: string, params = {}) =>
    new Promise<any>((r) => {
      waiting[++id] = r;
      ws.send(JSON.stringify({ id, method, params }));
    });
  const ev = async (x: string) => {
    const r = await cmd('Runtime.evaluate', { expression: x, returnByValue: true, awaitPromise: true });
    if (r.exceptionDetails) errors.push(x + ': ' + r.exceptionDetails.exception?.description);
    return r.result.value;
  };
  await cmd('Runtime.enable');
  await cmd('Page.enable');
  const stop = async () => {
    ws.close();
    chrome.kill();
    await chrome.status;
    await Deno.remove(profile, { recursive: true }).catch(() => {});
  };
  return { cmd, ev, errors, stop };
}
