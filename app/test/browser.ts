// Operates the built editor (docs/editor) in a real Chrome, connected to the real pedal firmware running
// on this computer (virtual.ts), and checks what happens. deno task browser [folder for screenshots]
import { MODULE_IDS } from '../src/modules/index.ts';
import { VirtualPedal } from '../virtual.ts';
import { sleep, startChrome } from './chrome.ts';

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
const { cmd, ev, errors, stop } = await startChrome();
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
ok('overwriting asks', await has('Overwrite Preset 1?'));
const cut = () =>
  ev(
    "[...document.querySelectorAll('.snds > div, .snds button')].some((d) => d.scrollWidth > d.clientWidth + 1 || d.offsetHeight > (innerWidth > 760 ? 34 : 90))",
  );
const tight: string[] = [];
for (const [w, h] of [[1100, 900], [1100, 650], [800, 700], [390, 844], [360, 640]]) {
  await size(w, h);
  if ((await cut()) || (await wide())) tight.push(`${w}x${h}`);
  if (h === 650) await shot('low');
}
await size(1100, 900);
await shot('asking');
ok('presets fit at every window size ' + tight, !tight.length && (await has('Overwrite Preset 1?')));
await click('[data-row="k0"]');
ok('any other click withdraws it', !(await has('Overwrite Preset 1?')));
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
await click('.pedal [data-sw="0"] circle');
ok('switch: a click on the lever flips it', (await value('s0')) !== 'Square');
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
await click('[data-act="undo"]');
ok('undo: back to the pedal', !(await has('needs restart')) && (await disabled('[data-act=restart]')) && !(await has('Until then')));
await click('[data-slot="1"]');
await click('[data-use="vestige"]');
await click('[data-act="disconnect"]');
await click('[data-act="connect"]');
ok('connecting again: the pedal counts', (await until(CONNECTED)) && !(await has('needs restart')) && !(await has('VESTIGE')));
await click('[data-slot="1"]');
await click('[data-use="vestige"]');
await shot('waits');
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

// ---- undo, on the real firmware: what the editor shows after a second is what the pedal plays ----
await go('?pedal=virtual');
await until(CONNECTED);
const back = async () => {
  await click('[data-act="back"]');
  await sleep(900);
};
const all = () => ev("[...document.querySelectorAll('[data-row] .val')].map(v=>v.innerText).join(' | ')+document.querySelector('.snds').innerText");
ok('nothing to undo after connecting', await disabled('[data-act="back"]'));
await click('[data-slot="0"]');
await click('[data-snd="0"]');
await drag(0, 30);
await sleep(300);
const trail = [await all()];
const doing: [string, () => Promise<unknown>][] = [
  ['knob', () => drag(0, 50)],
  ['same knob again', () => drag(0, -30)],
  ['switch', () => click('[data-row="s0"]').then(() => ev("document.querySelector('[data-set][aria-pressed=false]').click()"))],
  ['example', () => click('[data-ex="1"]')],
  ['knob in the example', () => drag(5, -40)],
  ['preset', () => click('[data-snd="1"]')],
  ['knob in the preset', () => drag(2, -35)],
  ['preset overwritten', () => click('[data-save="1"]').then(() => click('[data-save="1"]')).then(() => sleep(1000))],
  ['current', () => click('[data-snd="0"]')],
  ['module switch', () => click('[data-slot="2"]')],
];
for (const [, f] of doing) {
  await f();
  await sleep(900);
  trail.push(await all());
}
for (let i = doing.length; i > 0; i--) {
  if (i % 2) await back();
  else {
    await ev("dispatchEvent(new KeyboardEvent('keydown',{key:'z',ctrlKey:true,cancelable:true}))");
    await sleep(900);
  }
  const now = await all();
  ok(`undo: ${doing[i - 1][0]}${now === trail[i - 1] ? '' : ` ${trail[i - 1]} <> ${now}`}`, now === trail[i - 1] && trail[i] !== trail[i - 1]);
}
await click('[data-snd="1"]');
await sleep(900);
const kept = await all();
await go('?pedal=virtual');
await until(CONNECTED);
await click('[data-snd="1"]');
await sleep(900);
const after = await all();
ok('the overwritten preset is back on the pedal' + (after === kept ? '' : ` ${kept} <> ${after}`), after === kept);
await click('[data-snd="0"]');
await shot('undo');

// ---- with a finger ----
await size(390, 844);
await cmd('Emulation.setTouchEmulationEnabled', { enabled: true });
await go('?pedal=virtual');
await until(CONNECTED);
ok('nothing covers the pedal at first', !(await ev("!!document.querySelector('.focus')")));
await shot('phone-start');
const tap = async (q: string) => {
  await ev(`document.querySelector('${q}').scrollIntoView({block:'center'})`);
  await sleep(80);
  const b = await ev(`(()=>{const r=document.querySelector('${q}').getBoundingClientRect();return {x:r.x+r.width/2,y:r.y+r.height/2}})()`);
  await cmd('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [b] });
  await cmd('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  await sleep(500);
};
const position = () => ev('[0,1,2].find(j=>document.querySelector(`.focus [data-set="0,${j}"]`)?.ariaPressed===\'true\')');
await tap('.pedal [data-sw="0"] circle');
const first = await position();
await tap('.pedal [data-sw="0"] circle');
ok('a tap on the switch flips it', first !== undefined && (await position()) === (first + 1) % 3);
await tap('.pedal [data-sw="0"] [data-opt="0,1"]');
ok('... anywhere on it', (await position()) === (first + 2) % 3);
await tap('.focus [data-set="0,1"]');
ok('big buttons below', (await position()) === 1 && (await ev("document.querySelector('.focus [data-set]').offsetHeight")) >= 48);
ok(
  'the explanation does not cover the switch',
  await ev(
    "document.querySelector('.pedal [data-sw=\"0\"]').getBoundingClientRect().bottom<=document.querySelector('.focus').getBoundingClientRect().top",
  ),
);
ok('phone: nothing too wide', !(await wide()));
await shot('phone-switch');
await tap('[data-act="close-focus"]');
ok('closes', !(await ev("!!document.querySelector('.focus')")));
const swipe = async (q: string) => {
  await ev('scrollTo(0,0)');
  await sleep(80);
  const b = await ev(`(()=>{const r=document.querySelector('${q}').getBoundingClientRect();return {x:r.x+r.width/2,y:r.y+r.height/2}})()`);
  await cmd('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [b] });
  for (let d = 15; d <= 120; d += 15) {
    await cmd('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x: b.x, y: b.y - d }] });
    await sleep(16);
  }
  const y = await ev('scrollY');
  await cmd('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  await sleep(400);
  return y;
};
const turned = () => ev(`document.querySelector('.pedal [data-k="1"]').ariaValueNow`), still = await turned();
ok('swiping over a switch scrolls the page', (await swipe('.pedal [data-sw="1"]')) > 50);
ok('swiping over a label scrolls and turns nothing', (await swipe('.pedal [data-k="1"] text')) > 50 && (await turned()) === still);
const moved = await swipe('.pedal [data-k="1"] .grip');
ok(`swiping on a knob turns it (page ${moved}, knob ${still} > ${await turned()})`, moved === 0 && (await turned()) !== still);
await cmd('Emulation.setTouchEmulationEnabled', { enabled: false });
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
ok('backup saved', (await until('!!window.saved')) && (await has('Backup saved as nitrotron3-')));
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

// ---- the manual: from its published place next to the editor ----
const manual = await ev("new URL(document.querySelector('[data-act=manual]').getAttribute('href'),'https://x/docs/editor/').pathname");
ok('the manual is where the link leads', (await Deno.stat(new URL('../..' + manual, import.meta.url))).size > 100000);

// ---- update, with a simulated bootloader ----
await cmd('Page.addScriptToEvaluateOnNewDocument', {
  source: (await Deno.readTextFile(new URL('fake-bootloader.js', import.meta.url))) +
    ";window.boot=new FakeBootloader();Object.defineProperty(navigator,'usb',{value:{getDevices:async()=>performance.now()>(window.bootAt??1e12)?[window.boot]:[],requestDevice:async()=>window.boot}});",
});
const took = Date.now();
const installed = (name: string) => `document.querySelector('[data-step=done] h3')?.innerText==='${name} is installed'`;
const at = () => ev("[...document.querySelectorAll('.steps li')].map(l=>(l.ariaCurrent?'>':'')+l.innerText.replace(/\\s+/g,' ')).join(', ')");
const chooseReady = "document.querySelector('[data-act=choose]')?.disabled===false";
await go('#firmware');
await shot('firmware-alone');
const release = JSON.parse(await Deno.readTextFile(new URL('../public/firmware/manifest.json', import.meta.url))).firmware[0];
ok('offers the newest version', (await has(release.version)) && (await has(release.changes[0])) && !(await disabled('[data-act="update"]')));
await click('[data-act="update"]');
ok('loads it', await until(`document.querySelector('h2').innerText==='Update to ${release.version}'`));
await ev('window.bootAt=0');
ok('the released firmware can be installed', await until(installed(release.version), 60000));
await shot('update-release');
await ev('localStorage.clear();window.boot=new FakeBootloader();window.bootAt=1e12');
await click('[data-act="close"]');
await file('firmware', 'wrong.bin', 'new Uint8Array(9000)');
ok('a wrong firmware is refused', await has('not a firmware for this pedal'));
await file('firmware', 'beta.bin', 'fakeFirmware()');
ok('says how to get into update mode', await has('Hold both footswitches for 2 seconds'));
ok('all steps from the start: ' + (await at()), (await at()) === '>1 Update mode, 2 Choose pedal, 3 Install, 4 Done');
await shot('update-1-mode');
await click('[data-act="next"]');
ok('waits until the pedal is ready', !(await ev(chooseReady)) && (await until(chooseReady, 9000)));
await click('[data-act="choose"]');
ok('installed', (await until(installed('beta.bin'), 60000)) && (await ev('window.boot.started===0x90040000')));
await click('[data-act="close"]');
ok('finish leads back', await has('Firmware and backup'));
await file('firmware', 'beta.bin', 'fakeFirmware()');
await click('[data-act="next"]');
ok('known to the browser: no step to choose: ' + (await at()), (await at()) === '1 Update mode, >2 Install, 3 Done');
await ev('window.boot=new FakeBootloader();window.bootAt=performance.now()+500');
ok('... and it goes on by itself', await until(installed('beta.bin'), 60000));
await go('#firmware');
await file('firmware', 'beta.bin', 'fakeFirmware()');
await ev('window.boot=new FakeBootloader({failAt:20});window.bootAt=0');
ok('a stopped update says so', await until("document.querySelector('[data-step=install] h3')?.innerText==='The update stopped'"));
await shot('update-stopped');
await ev('window.boot=new FakeBootloader()');
await click('[data-act="again"]');
ok('... and can be repeated', await until(installed('beta.bin'), 60000));
console.log('updates took', Date.now() - took, 'ms');
await ev('localStorage.clear()');

// ---- the same with a connected pedal: the virtual one behind the browser's serial port ----
await cmd('Page.addScriptToEvaluateOnNewDocument', {
  source:
    `{let ws;const port={async open(){const s=ws=new WebSocket('ws://'+location.host+'/pedal');await new Promise((y,n)=>{s.onopen=y;s.onerror=s.onclose=n});
    this.readable=new ReadableStream({start(c){s.onmessage=(m)=>c.enqueue(new TextEncoder().encode(m.data));s.onclose=()=>{try{c.close()}catch{}}}});
    this.writable=new WritableStream({write(d){s.send(new TextDecoder().decode(d))}})},async close(){ws.close()}};
    Object.defineProperty(navigator,'serial',{value:Object.assign(new EventTarget(),{getPorts:async()=>[port],requestPort:async()=>port})});
    window.saves=0;const o=URL.createObjectURL;URL.createObjectURL=(b)=>{window.saves++;return o(b)}}`,
});
const connectedAgain = "document.body.innerText.includes('Pedal connected')";
for (const [button, saves] of [['with-backup', 1], ['without-backup', 0]] as const) {
  await go('#firmware');
  ok('connected', await until(connectedAgain));
  await file('firmware', 'beta.bin', 'fakeFirmware()');
  ok(
    'asks about the backup, nothing happens before',
    (await has('Save a backup first?')) && (await ev('window.saves===0')) && (await ev(connectedAgain)),
  );
  await shot('update-1-backup');
  await click('[data-act="cancel"]');
  ok('cancel: nothing happened', (await ev(connectedAgain)) && !(await has('Switch the pedal off')));
  await file('firmware', 'beta.bin', 'fakeFirmware()');
  await click(`[data-act="${button}"]`);
  // every screen and every state the player sees from here on
  await ev(
    `(()=>{window.seen=[];const look=()=>{const s=document.querySelector('.set section').dataset.step+' | '+document.querySelector('.conn span').innerText;if(window.seen.at(-1)!==s)window.seen.push(s)};look();new MutationObserver(look).observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true})})()`,
  );
  await sleep(100);
  ok(`${button}: ` + (await at()), (await at()) === (saves ? '1 Backup, >2 Choose pedal, 3 Install, 4 Done' : '1 Backup, >2 Install, 3 Done'));
  ok('file saved and named', (await has('Backup saved as nitrotron3-')) === !!saves && (await ev(`window.saves===${saves}`)));
  await shot(saves ? 'update-2-wait' : 'update-3-starting');
  if (saves) {
    // the first update in this browser: it has to ask
    await until(chooseReady, 9000);
    await shot('update-2-choose');
    await click('[data-act="choose"]');
  } else await ev('window.bootAt=performance.now()+6000'); // slower than the first-time wait
  ok('installed and connected again', await until(installed('beta.bin'), 60000));
  await sleep(300);
  const screens = (await ev('window.seen')).join(' > ');
  ok(
    'each screen once, in order: ' + screens,
    screens === (saves ? 'choose | Pedal in update mode > ' : '') +
        'install | Pedal in update mode > install | Pedal restarts > install | Pedal connected > done | Pedal connected',
  );
  await shot('update-4-done');
}
await go('#firmware');
await until(connectedAgain);
await ev('localStorage.clear()');
await file('firmware', 'beta.bin', 'fakeFirmware()');
await click('[data-act="without-backup"]');
await click('[data-act="cancel"]');
ok('cancelled in update mode: says what to do', await has('Switch the pedal off and on'));
await click('[data-act="close"]');
await size(390, 844);
await file('firmware', 'beta.bin', 'fakeFirmware()');
ok('update fits a phone', !(await wide()));
await shot('update-phone');
await size(1100, 900);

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
await stop();
await pedal.stop();
await server.shutdown();
await Deno.remove(flash).catch(() => {});
console.log(bad ? `${bad} FAILED` : 'ALL OK');
Deno.exit(bad ? 1 : 0);
