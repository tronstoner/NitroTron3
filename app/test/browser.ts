// Operates the built editor (docs/editor) in a real Chrome, connected to the real pedal firmware running
// on this computer (virtual.ts), and checks what happens. deno task browser [folder for screenshots]
import { MODULE_IDS } from '../src/modules/index.ts';
import { VirtualPedal } from '../virtual.ts';

const CHROME = Deno.env.get('CHROME') ?? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const shots = Deno.args[0], root = new URL('../../docs/editor/', import.meta.url).pathname;
const TYPES: Record<string, string> = { html: 'text/html', js: 'text/javascript', css: 'text/css' };
const flash = await Deno.makeTempFile();
await Deno.remove(flash);
const pedal = await VirtualPedal.create(flash);
const server = Deno.serve({ port: 0, hostname: '127.0.0.1', onListen() {} }, async (r) => {
  if (new URL(r.url).pathname === '/pedal') return pedal.connect(r);
  const path = new URL(r.url).pathname.replace(/\/$/, '/index.html').slice(1);
  try {
    return new Response(await Deno.readFile(root + path), {
      headers: { 'content-type': TYPES[path.split('.').pop()!] ?? 'application/octet-stream' },
    });
  } catch {
    return new Response('', { status: 404 });
  }
});
const base = `http://127.0.0.1:${server.addr.port}/`;
const profile = await Deno.makeTempDir();
const chrome = new Deno.Command(CHROME, {
  args: ['--headless=new', '--disable-gpu', '--remote-debugging-port=9388', `--user-data-dir=${profile}`, 'about:blank'],
  stdout: 'null',
  stderr: 'null',
}).spawn();
const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));
let target: { webSocketDebuggerUrl: string } | undefined;
for (let i = 0; i < 60 && !target; i++) {
  await sleep(200);
  try {
    target = (await (await fetch('http://127.0.0.1:9388/json')).json()).find((x: { type: string }) => x.type === 'page');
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
const size = async (w: number, h: number) => {
  await cmd('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: 1, mobile: w < 500 });
  await sleep(120);
};
const shot = async (n: string) => {
  if (shots) {
    await Deno.writeFile(
      `${shots}/${n}.png`,
      Uint8Array.from(atob((await cmd('Page.captureScreenshot', { captureBeyondViewport: true })).data), (c) => c.charCodeAt(0)),
    );
  }
};
const go = async (path: string) => {
  await cmd('Page.navigate', { url: 'about:blank' });
  await cmd('Page.navigate', { url: base + path });
  for (let i = 0; i < 50 && !(await ev("!!document.querySelector('.pedal svg, .set')")); i++) await sleep(50);
  await sleep(100);
};
await cmd('Runtime.enable');
await cmd('Page.enable');

let bad = 0;
const ok = (n: string, b: unknown) => {
  if (!b) bad++;
  console.log(b ? 'ok  ' : 'FAIL', n);
};
// real mouse input, so covered or tiny targets fail
const box = async (q: string) =>
  JSON.parse(
    await ev(
      `(()=>{const e=document.querySelector(${
        JSON.stringify(q)
      });if(!e)return 'null';e.scrollIntoView({block:'nearest'});return JSON.stringify(e.getBoundingClientRect())})()`,
    ),
  );
const mouse = (type: string, x: number, y: number) =>
  cmd('Input.dispatchMouseEvent', { type, x, y, button: 'left', clickCount: 1, buttons: type === 'mouseReleased' ? 0 : 1 });
const click = async (q: string) => {
  const b = await box(q);
  if (!b) {
    errors.push('not there: ' + q);
    return;
  }
  const x = b.x + b.width / 2, y = b.y + b.height / 2;
  await mouse('mousePressed', x, y);
  await mouse('mouseReleased', x, y);
  await sleep(40);
};
const drag = async (k: number, up: number) => {
  const b = await box(`.pedal [data-k="${k}"]`), x = b.x + b.width / 2, y = b.y + 45;
  await mouse('mousePressed', x, y);
  await mouse('mouseMoved', x, y - up / 2);
  await mouse('mouseMoved', x, y - up);
  await mouse('mouseReleased', x, y - up);
  await sleep(40);
};
const CODES: Record<string, number> = { Escape: 27, ArrowUp: 38 };
const key = async (k: string) => {
  for (const type of ['rawKeyDown', 'keyUp']) await cmd('Input.dispatchKeyEvent', { type, key: k, code: k, windowsVirtualKeyCode: CODES[k] });
  await sleep(40);
};
const has = (t: string) => ev(`document.body.innerText.includes(${JSON.stringify(t)})`);
const value = (row: string) => ev(`document.querySelector('[data-row="${row}"] .val').innerText`);
const pressed = (q: string) => ev(`document.querySelector('${q}').getAttribute('aria-pressed')==='true'`);
const disabled = (q: string) => ev(`document.querySelector('${q}').disabled`);
const wide = () => ev('document.documentElement.scrollWidth>innerWidth');

// ---- without a pedal ----
await size(1100, 900);
await go('');
ok(
  'without a pedal: says so, nothing to save or restart',
  (await has('No pedal connected')) && (await disabled('[data-save="1"]')) && !(await ev("!!document.querySelector('[data-act=restart]')")),
);
await click('[data-ex="2"]');
ok('examples play without a pedal', (await pressed('[data-ex="2"]')) && (await value('k4')).startsWith('FM'));
await shot('explore');

const until = async (x: string, ms = 6000) => {
  for (let i = 0; i < ms / 50; i++) {
    if (await ev(x)) return true;
    await sleep(50);
  }
  return false;
};
const CONNECTED = "document.body.innerText.includes('Virtual pedal connected')";

// ---- with a pedal ----
await go('?pedal=virtual');
await until(CONNECTED);
await drag(3, 30);
await click('[data-save="1"]');
await click('[data-snd="0"]');
await shot('start');
ok('pedal and presets visible at 900 px', await ev("document.querySelector('.exs').getBoundingClientRect().bottom<=900"));
const before = await value('k3');
await click('.pedal [data-k="3"]');
ok(
  'a click on a knob only selects',
  (await value('k3')) === before && (await ev(`document.querySelector('[data-row="k3"]').getAttribute('aria-expanded')==='true'`)),
);
await drag(4, 60);
ok('dragging turns it', (await value('k4')).startsWith('FM'));
await drag(4, 400);
ok('full right is reached', (await value('k4')) === 'FM 100 %');
await drag(4, -400);
await click('[data-snd="1"]');
const preset = await value('k4');
await drag(4, 50);
ok('preset: change is marked', (await has('changed')) && (await value('k4')) !== preset);
await click('[data-snd="0"]');
await click('[data-snd="1"]');
ok('... and dropped on loading', (await value('k4')) === preset);
await click('[data-save="2"]');
ok('save into an empty preset at once', await pressed('[data-snd="2"]'));
await drag(4, 40);
await click('[data-save="1"]');
ok('overwriting asks', await has('Overwrite?'));
const cut = () =>
  ev(
    "[...document.querySelectorAll('.snds > div')].some((d) => d.scrollWidth > d.clientWidth || [...d.querySelectorAll('button')].some((b) => b.scrollWidth > b.clientWidth) || d.offsetHeight > 46)",
  );
const tight: string[] = [];
for (const [w, h] of [[1100, 900], [1100, 650], [800, 700], [390, 844], [360, 640]]) {
  await size(w, h);
  if ((await cut()) || (await wide())) tight.push(`${w}x${h}`);
  if (h === 650) await shot('low');
}
await size(1100, 900);
ok('presets fit at every window size ' + tight, !tight.length && (await has('Overwrite?')));
await click('[data-row="k0"]');
ok('any other click withdraws it', !(await has('Overwrite?')));
await click('[data-save="1"]');
await click('[data-save="1"]');
ok('second click overwrites', (await pressed('[data-snd="1"]')) && !(await has('changed')));
await click('[data-ex="1"]');
ok('example', (await pressed('[data-ex="1"]')) && (await value('s1')) === 'Direct');
await shot('example');
await click('.pedal [data-opt="0,2"]');
ok('switch: first click selects', (await value('s0')) === 'Saw');
await click('.pedal [data-opt="0,2"]');
ok('switch: second click switches', (await value('s0')) === 'Square');
await click('.pedal [data-opt="2,1"]');
await click('.pedal [data-opt="2,1"]');
ok('SW3 changes the module', await pressed('[data-slot="1"]'));
await click('[data-set="2,0"]');
ok('switch from the list', await pressed('[data-slot="0"]'));
await click('.pedal [data-k="2"]');
await key('ArrowUp');
await key('ArrowUp');
ok('keyboard turns the knob and keeps the focus', (await value('k2')) === '+11 cents' && (await ev("document.activeElement.dataset.k==='2'")));

await click('[data-slot="1"]');
await click('[data-slot="1"]');
ok('picker opens', await ev("document.querySelector('dialog').open"));
await shot('picker');
await key('Escape');
await sleep(100);
ok('Escape closes it', !(await ev("!!document.querySelector('dialog')")));
await click('[data-slot="1"]');
await click('[data-use="vestige"]');
await sleep(1400);
ok(
  'no restart by itself',
  (await has('needs restart')) && (await has('Until then, Sprawl plays in this position')) && (await disabled('[data-save="1"]')) &&
    !(await disabled('[data-act=restart]')),
);
await shot('waiting');
await click('[data-act=restart]');
ok('restart only on the button', await has('Pedal restarts'));
ok('comes back by itself', await until(CONNECTED));
await sleep(200);
ok('then it runs', !(await has('needs restart')) && !(await disabled('[data-save="1"]')));
pedal.hand('sw 2 1'); // after a restart the switch on the pedal decides
await sleep(250);
pedal.hand('knob 4 0.95');
await sleep(250);
ok('a knob on the pedal turns in the editor', (await value('k4')).startsWith('Fade'));
pedal.hand('sw 2 2');
await sleep(250);
ok('the module switch on the pedal, too', await pressed('[data-slot="2"]'));
pedal.hand('sw 2 1');
await sleep(250);
await click('[data-act="disconnect"]');
await drag(4, -200);
ok('disconnected: explores alone', (await has('No pedal connected')) && (await disabled('[data-save="1"]')));
await click('[data-act="connect"]');
await until(CONNECTED);
await sleep(200);
ok('connecting shows the pedal again', (await value('k4')).startsWith('Fade'));
await click('[data-row="k1"]');
await shot('time');
await click('nav a[href="#settings"]');
await sleep(80);
await ev("(()=>{const x=document.querySelector('[data-sens=vestige]');x.value=4;x.dispatchEvent(new Event('input',{bubbles:true}))})()");
await sleep(50);
ok('sensitivity', await has('+4 dB'));
pedal.hand('input 0.3');
await sleep(300);
ok('meter shows playing', await until("document.body.innerText.includes('detects your playing')"));
await shot('meter');
pedal.hand('input 0');
ok('... and silence', await until("document.body.innerText.includes('Too quiet for')"));
await click('[data-inst=guitar]');
await sleep(100);
ok('guitar waits', await has('Restart the pedal to switch to guitar'));
await shot('settings');
await size(390, 844);
ok('settings fit a phone', !(await wide()));
await shot('settings-phone');
await click('nav a[href="#editor"]');
await sleep(80);
ok('editor fits a phone', !(await wide()));
await shot('phone');
await size(1100, 900);

// ---- backup, on the real firmware ----
await go('?pedal=virtual#firmware');
await until(CONNECTED);
await sleep(300);
const file = async (which: string, name: string, text: string) => {
  await ev(
    `(()=>{const i=document.querySelector('[data-file=${which}]'),d=new DataTransfer();d.items.add(new File([${text}],${
      JSON.stringify(name)
    }));i.files=d.files;i.dispatchEvent(new Event('change',{bubbles:true}))})()`,
  );
  await sleep(150);
};
await ev('(()=>{window.saved=null;const o=URL.createObjectURL;URL.createObjectURL=(b)=>{b.text().then((t)=>window.saved=t);return o(b)}})()');
await click('[data-act="backup"]');
ok('backup saved', (await until('!!window.saved')) && (await has('Saved as nitrotron3-')));
await shot('firmware');
await click('nav a[href="#editor"]');
await sleep(80);
await click('[data-slot="0"]');
await click('[data-ex="0"]');
await click('[data-save="2"]');
await click('[data-save="2"]');
await sleep(200);
await click('nav a[href="#firmware"]');
await sleep(80);
await file('backup', 'x.json', '"nonsense"');
ok('a wrong file is refused', await has('This file is not a backup.'));
await file('backup', 'x.json', 'window.saved');
ok('asks before replacing', await has('Replace everything on the pedal'));
await shot('restore');
await click('[data-act="restore"]');
ok('restored', await until("document.body.innerText.includes('The backup is on the pedal.')"));
await size(390, 844);
ok('firmware page fits a phone', !(await wide()));
await size(1100, 900);

// ---- update, with a simulated bootloader ----
await cmd('Page.addScriptToEvaluateOnNewDocument', {
  source: (await Deno.readTextFile(new URL('fake-bootloader.js', import.meta.url))) +
    ";window.boot=new FakeBootloader();Object.defineProperty(navigator,'usb',{value:{getDevices:async()=>[],requestDevice:async()=>window.boot}});",
});
await go('#firmware');
ok('nothing released yet: only from a file', (await has('No version released yet.')) && (await disabled('[data-act="update"]')));
await file('firmware', 'wrong.bin', 'new Uint8Array(9000)');
ok('a wrong firmware is refused', await has('not a firmware for this pedal'));
await file('firmware', 'beta.bin', 'fakeFirmware()');
ok('says how to get into update mode', await has('hold both footswitches for 2 seconds'));
await shot('update');
await click('[data-act="choose"]');
ok('installed', (await until("document.body.innerText.includes('beta.bin is installed')")) && (await ev('window.boot.started===0x90040000')));

// ---- labels in every switch position ----
pedal.hand('sw 2 0');
const seen = new Set<string>();
for (const m of MODULE_IDS) {
  await go('?pedal=virtual');
  await until(CONNECTED);
  await click('[data-slot="0"]');
  await click(`[data-use="${m}"]`);
  await sleep(60);
  for (let a = 0; a < 3; a++) {
    for (let b = 0; b < 3; b++) {
      for (const k of [-300, 160, 300]) {
        for (const [i, p] of [[0, a], [1, b]]) {
          await click(`.pedal [data-opt="${i},${p}"]`);
          await click(`.pedal [data-opt="${i},${p}"]`);
        }
        await drag(0, k);
        await drag(1, k);
        const r = await ev(`(()=>{const out=[];if(/undefined|NaN/.test(document.querySelector('main').innerHTML))out.push('undefined');
      document.querySelectorAll('.pedal [data-k],.pedal [data-sw]').forEach(g=>{const r=g.querySelector('rect').getBoundingClientRect(),t=[...g.querySelectorAll('text')].filter(t=>t.textContent).map(t=>[t.textContent,t.getBoundingClientRect()]);
      t.forEach(([n,p])=>{if(p.left<r.left-1||p.right>r.right+1)out.push(n+' too wide')});
      for(let i=0;i<t.length;i++)for(let j=i+1;j<t.length;j++){const A=t[i][1],B=t[j][1];if(A.left<B.right-1&&B.left<A.right-1&&A.top<B.bottom-6&&B.top<A.bottom-6)out.push(t[i][0]+' overlaps '+t[j][0])}});return out.join(', ')})()`);
        if (r) seen.add(`${m} ${a}${b}: ${r}`);
      }
    }
  }
  const high = () => ev("document.querySelector('.left').offsetHeight"), rest = await high();
  for (const n of [0, 1, 2]) {
    await click(`[data-ex="${n}"]`);
    await drag(4, 30);
    if ((await high()) !== rest || (await ev("document.querySelector('.exs').offsetHeight")) > 40) seen.add(`${m}: presets jump or wrap`);
  }
  await shot('module-' + m);
}
ok('labels fit in every switch position ' + [...seen].slice(0, 5).join(' | '), !seen.size);
ok('no errors ' + errors.slice(0, 5).join(' | '), !errors.length);
ws.close();
chrome.kill();
await chrome.status;
await pedal.stop();
await server.shutdown();
await Deno.remove(flash).catch(() => {});
await Deno.remove(profile, { recursive: true }).catch(() => {});
console.log(bad ? `${bad} FAILED` : 'ALL OK');
Deno.exit(bad ? 1 : 0);
