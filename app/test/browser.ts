// Operates the built editor (docs/editor) in a real Chrome, connected to the real pedal firmware running
// on this computer (virtual.ts), and checks what happens. In sections, each with its own pedal and Chrome:
// deno task browser [section] [folder for screenshots, or --shots=folder]; without a section all of them.
import { MODULE_IDS } from '../src/modules/index.ts';
import { VirtualPedal } from '../virtual.ts';
import { sleep, startChrome } from './chrome.ts';

const root = new URL('../../docs/editor/', import.meta.url).pathname;
const TYPES: Record<string, string> = { html: 'text/html', js: 'text/javascript', css: 'text/css' };
/** Longest first: the order in which a full run starts them. */
const NAMES = [
  'update-file',
  'update-pedal',
  'update-again',
  'update',
  'undo',
  'labels',
  'modules',
  'touch',
  'backup',
  'settings',
  'presets',
  'explore',
  'android',
];
const AT_ONCE = 4;
/** Generous, for a busy computer: only a check that fails waits this long. */
const WAIT_MS = 20000, SECTION_MS = 180000;

const args = Deno.args.filter((a) => !a.startsWith('--shots='));
const only = NAMES.includes(args[0]) ? args.shift() : undefined;
const shots = Deno.args.find((a) => a.startsWith('--shots='))?.slice(8) ?? args.shift();
if (args.length || (shots && !only && !(await Deno.stat(shots).catch(() => null))?.isDirectory)) {
  console.log(`unknown section or no such folder: ${args[0] ?? shots}\nsections: ${NAMES.join(' ')}`);
  Deno.exit(1);
}

// ---- all sections: each in a process of its own, a few at a time ----
async function runAll() {
  const began = Date.now(), todo = [...NAMES];
  (await VirtualPedal.create(await Deno.makeTempFile())).stop(); // builds the firmware once, before all want it
  let failed = 0;
  const next = async () => {
    for (let name = todo.shift(); name; name = todo.shift()) {
      const from = Date.now();
      const { code, stdout, stderr } = await new Deno.Command(Deno.execPath(), {
        args: ['run', '-A', import.meta.filename!, name, ...(shots ? [`--shots=${shots}`] : [])],
      }).output();
      const decode = new TextDecoder(), lines = decode.decode(stdout).trimEnd().split('\n').filter((l) => !/^(ALL OK|\d+ FAILED)$/.test(l));
      const fails = lines.filter((l) => l.startsWith('FAIL')).length;
      failed += fails || (code ? 1 : 0);
      console.log(`== ${name}, ${((Date.now() - from) / 1000).toFixed(1)} s\n${lines.join('\n')}`);
      if (code && !fails) console.log(`FAIL ${name} stopped\n${decode.decode(stderr)}`);
    }
  };
  await Promise.all(Array.from({ length: AT_ONCE }, next));
  console.log(`== all, ${((Date.now() - began) / 1000).toFixed(1)} s`);
  console.log(failed ? `${failed} FAILED` : 'ALL OK');
  Deno.exit(failed ? 1 : 0);
}
if (!only) await runAll();

// ---- one section ----
const flash = await Deno.makeTempFile();
await Deno.remove(flash);
const pedal = await VirtualPedal.create(flash);
// the built editor as it is now: a build while the test runs does not pull files away
const files = new Map<string, Uint8Array<ArrayBuffer>>();
async function read(dir: string) {
  for await (const e of Deno.readDir(root + dir)) {
    if (e.isDirectory) await read(dir + e.name + '/');
    else files.set(dir + e.name, await Deno.readFile(root + dir + e.name));
  }
}
await read('');
const server = Deno.serve({ port: 0, hostname: '127.0.0.1', onListen() {} }, async (r) => {
  if (new URL(r.url).pathname === '/pedal') return pedal.connect(r);
  const path = new URL(r.url).pathname.replace(/\/$/, '/index.html').slice(1);
  const file = files.get(path);
  if (!file) return new Response('', { status: 404 });
  return new Response(file, { headers: { 'content-type': TYPES[path.split('.').pop()!] ?? 'application/octet-stream' } });
});
const base = `http://127.0.0.1:${server.addr.port}/`;
const { cmd, ev, errors, stop } = await startChrome();
setTimeout(async () => {
  console.log('FAIL', only, 'takes too long\n1 FAILED');
  await stop();
  await pedal.stop();
  Deno.exit(1);
}, SECTION_MS);
// what the editor sent and what the pedal answered, over either connection
await cmd('Page.addScriptToEvaluateOnNewDocument', {
  source: `{const W=WebSocket;window.sent=window.acked=0;window.sentAt=0;window.WebSocket=class extends W{
    constructor(u){super(u);this.addEventListener('message',(m)=>{for(const a of String(m.data).matchAll(/^P (\\d+)/gm))window.acked=+a[1]})}
    send(d){const n=parseInt(d);if(n){window.sent=n;window.acked=Math.min(window.acked,n-1);window.sentAt=Date.now()}super.send(d)}}}`,
});
/** Until the page is drawn again. */
const frames = () => ev('new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))');
const until = async (x: string, ms = WAIT_MS) => {
  for (const end = Date.now() + ms; Date.now() < end; await sleep(25)) if (await ev(x)) return true;
  return false;
};
/** Until the pedal's answer to the last command is here and shown. */
const answered = async () => {
  await until('window.acked>=window.sent && Date.now()-window.sentAt>100');
  await frames();
};
/** Until neither the page nor this element moves any more. */
const atRest = (q: string) =>
  ev(
    `new Promise(r=>{let was='',same=0;const look=()=>{const now=scrollY+' '+document.querySelector('${q}')?.getBoundingClientRect?.().top;same=now===was?same+1:0;was=now;same<6?requestAnimationFrame(look):r()};look()})`,
  );
const size = async (w: number, h: number) => {
  await cmd('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: 1, mobile: w < 500 });
  await frames();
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
  await until("!!document.querySelector('.pedal svg, .set')");
  await frames();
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
};
const drag = async (k: number, up: number) => {
  const b = await box(`.pedal [data-k="${k}"]`), x = b.x + b.width / 2, y = b.y + 45;
  await mouse('mousePressed', x, y);
  await mouse('mouseMoved', x, y - up / 2);
  await mouse('mouseMoved', x, y - up);
  await mouse('mouseReleased', x, y - up);
};
const CODES: Record<string, number> = { Escape: 27, ArrowUp: 38 };
const key = async (k: string) => {
  for (const type of ['rawKeyDown', 'keyUp']) await cmd('Input.dispatchKeyEvent', { type, key: k, code: k, windowsVirtualKeyCode: CODES[k] });
};
const has = (t: string) => ev(`document.body.innerText.includes(${JSON.stringify(t)})`);
const text = (row: string) => `document.querySelector('[data-row="${row}"] .val').innerText`;
const value = (row: string) => ev(text(row));
const isPressed = (q: string) => `document.querySelector('${q}').getAttribute('aria-pressed')==='true'`;
const pressed = (q: string) => ev(isPressed(q));
const disabled = (q: string) => ev(`document.querySelector('${q}').disabled`);
// not innerWidth: on a phone it grows with whatever is too wide
const wide = () => ev('document.documentElement.scrollWidth>document.documentElement.clientWidth');

// the button, not the words: a phone does not show them
const CONNECTED = "!!document.querySelector('[data-act=disconnect]')";
/** To another page by its link, and until it is there. */
const PAGES = { editor: '.pedal svg', settings: '[data-sens]', firmware: '[data-file=backup]' };
const nav = async (page: keyof typeof PAGES) => {
  await click(`nav a[href="#${page}"]`);
  await until(`!!document.querySelector('${PAGES[page]}')`);
  await frames();
};
/** The editor with the virtual pedal, connected. */
const open = async (page = '') => {
  await go('?pedal=virtual' + page);
  await until(CONNECTED);
  await answered();
};
const file = async (which: string, name: string, text: string) => {
  await ev(
    `(()=>{const i=document.querySelector('[data-file=${which}]'),d=new DataTransfer();d.items.add(new File([${text}],${
      JSON.stringify(name)
    }));i.files=d.files;i.dispatchEvent(new Event('change',{bubbles:true}))})()`,
  );
  await sleep(150);
};
/** A bootloader that waits behind the browser's USB. */
const simulateBootloader = async () => {
  await cmd('Page.addScriptToEvaluateOnNewDocument', {
    source: (await Deno.readTextFile(new URL('fake-bootloader.js', import.meta.url))) +
      ";window.boot=new FakeBootloader();Object.defineProperty(navigator,'usb',{value:{getDevices:async()=>performance.now()>(window.bootAt??1e12)?[window.boot]:[],requestDevice:async()=>window.boot}});",
  });
};
const installed = (name: string) => `document.querySelector('[data-step=done] h3')?.innerText==='${name} is installed'`;
const at = () => ev("[...document.querySelectorAll('.steps li')].map(l=>(l.ariaCurrent?'>':'')+l.innerText.replace(/\\s+/g,' ')).join(', ')");
const chooseReady = "document.querySelector('[data-act=choose]')?.disabled===false";

/** Update with a pedal connected: with a backup it is this browser's first one, without it a later one. */
const updatePedal = async (button: string, saves: number) => {
  await simulateBootloader();
  await cmd('Page.addScriptToEvaluateOnNewDocument', {
    source:
      `{let ws;const port={async open(){const s=ws=new WebSocket('ws://'+location.host+'/pedal');await new Promise((y,n)=>{s.onopen=y;s.onerror=s.onclose=n});
      this.readable=new ReadableStream({start(c){s.onmessage=(m)=>c.enqueue(new TextEncoder().encode(m.data));s.onclose=()=>{try{c.close()}catch{}}}});
      this.writable=new WritableStream({write(d){s.send(new TextDecoder().decode(d))}})},async close(){ws.close()}};
      Object.defineProperty(navigator,'serial',{value:Object.assign(new EventTarget(),{getPorts:async()=>[port],requestPort:async()=>port})});
      window.saves=0;const o=URL.createObjectURL;URL.createObjectURL=(b)=>{window.saves++;return o(b)}}`,
  });
  const connectedAgain = "document.body.innerText.includes('Pedal connected')";
  await go('#firmware');
  if (!saves) await ev("localStorage.setItem('nitrotron3-update-allowed','1')"); // as after a first update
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
  await until("document.querySelector('.set section').dataset.step!=='backup'");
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
  await sleep(300); // nothing more may follow
  const screens = (await ev('window.seen')).join(' > ');
  ok(
    'each screen once, in order: ' + screens,
    screens === (saves ? 'choose | Pedal in update mode > ' : '') +
        'install | Pedal in update mode > install | Pedal restarts > install | Pedal connected > done | Pedal connected',
  );
  await shot('update-4-done');
  if (!saves) return;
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
};

const SECTIONS: Record<string, () => Promise<void>> = {
  // ---- a phone: the virtual pedal as a USB device, in packets of 64 bytes ----
  async android() {
    await size(390, 844);
    await cmd('Network.setUserAgentOverride', { userAgent: 'Mozilla/5.0 (Linux; Android 14; Pixel 8) Chrome/148.0.0.0 Mobile Safari/537.36' });
    await cmd('Page.addScriptToEvaluateOnNewDocument', {
      source: `{let ws,bytes=[],wake=()=>{},allowed=false;
        const point=(direction)=>({direction,endpointNumber:1,packetSize:64}),face=(n,c,endpoints)=>({interfaceNumber:n,alternates:[{interfaceClass:c,endpoints}]});
        const device={vendorId:0x0483,productId:0x5740,configuration:null,claimed:[],
          async open(){const s=ws=new WebSocket('ws://'+location.host+'/pedal');bytes=[];await new Promise((y,n)=>{s.onopen=y;s.onerror=s.onclose=n});
            s.onmessage=(m)=>{bytes.push(...new TextEncoder().encode(m.data));wake()};s.onclose=()=>{bytes=null;wake()}},
          async selectConfiguration(){this.configuration={interfaces:[face(0,2,[]),face(1,10,[point('in'),point('out')])]}},
          async claimInterface(n){this.claimed.push(n)},async controlTransferOut(){},async close(){ws.close()},
          async transferOut(n,d){ws.send(new TextDecoder().decode(d))},
          async transferIn(n,length){while(bytes&&!bytes.length)await new Promise((r)=>wake=r);if(!bytes)throw new Error('disconnected');
            return {status:'ok',data:new DataView(Uint8Array.from(bytes.splice(0,length)).buffer)}}};
        Object.defineProperty(navigator,'usb',{value:Object.assign(new EventTarget(),{getDevices:async()=>allowed?[device]:[],requestDevice:async()=>{allowed=true;return device}})});
        Object.defineProperty(navigator,'serial',{value:Object.assign(new EventTarget(),{getPorts:async()=>[],requestPort:async()=>{throw new DOMException('none','NotFoundError')}})})}`,
    });
    const connected = "document.body.innerText.includes('Pedal connected')";
    await go('');
    await click('[data-act="connect"]');
    ok('android: connects over USB', await until(connected));
    await click('[data-ex="1"]');
    await sleep(1000); // the pedal has answered
    ok('android: plays an example', (await pressed('[data-ex="1"]')) && (await ev(connected)));
    await click('[data-slot="0"]');
    await click('[data-slot="0"]');
    await click('[data-use="vestige"]');
    await click('[data-act="restart"]');
    ok('android: comes back after a restart', (await until("document.body.innerText.includes('Pedal restarts')")) && (await until(connected, 20000)));
    ok('android: with the new module', !(await has('needs restart')) && (await has('VESTIGE')));
  },
  explore: async () => {
    await size(1100, 900);
    await go('');
    ok(
      'without a pedal: says so, nothing to save or restart',
      (await has('No pedal connected')) && (await disabled('[data-save="1"]')) && !(await ev("!!document.querySelector('[data-act=restart]')")),
    );
    await click('[data-ex="2"]');
    ok('examples play without a pedal', (await pressed('[data-ex="2"]')) && (await value('k4')).startsWith('FM'));
    await shot('explore');

    // the manual: from its published place next to the editor ----
    const manual = await ev("new URL(document.querySelector('[data-act=manual]').getAttribute('href'),'https://x/docs/editor/').pathname");
    ok('the manual is where the link leads', (await Deno.stat(new URL('../..' + manual, import.meta.url))).size > 100000);
  },
  presets: async () => {
    await open();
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
  },
  modules: async () => {
    await open();
    await click('[data-slot="1"]');
    await click('[data-slot="1"]');
    ok('picker opens', await ev("document.querySelector('dialog').open"));
    await shot('picker');
    await key('Escape');
    ok('Escape closes it', await until("!document.querySelector('dialog')"));
    await click('[data-slot="1"]');
    await click('[data-use="vestige"]');
    await sleep(1400); // longer than a restart by itself would take to show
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
    await answered();
    ok('then it runs', !(await has('needs restart')) && !(await disabled('[data-save="1"]')));
    pedal.hand('sw 2 1'); // after a restart the switch on the pedal decides
    await until(isPressed('[data-slot="1"]'));
    pedal.hand('knob 4 0.95');
    ok('a knob on the pedal turns in the editor', await until(`${text('k4')}.startsWith('Fade')`));
    pedal.hand('sw 2 2');
    ok('the module switch on the pedal, too', await until(isPressed('[data-slot="2"]')));
    pedal.hand('sw 2 1');
    await until(isPressed('[data-slot="1"]'));
    await click('[data-act="disconnect"]');
    await drag(4, -200);
    ok('disconnected: explores alone', (await has('No pedal connected')) && (await disabled('[data-save="1"]')));
    await click('[data-act="connect"]');
    await until(CONNECTED);
    await answered();
    ok('connecting shows the pedal again', (await value('k4')).startsWith('Fade'));
    await click('[data-row="k1"]');
    await shot('time');
  },
  settings: async () => {
    // Vestige in the middle position, playing, its last knob nearly full
    await open();
    await click('[data-slot="1"]');
    await click('[data-slot="1"]');
    await click('[data-use="vestige"]');
    await click('[data-act=restart]');
    await until(CONNECTED);
    pedal.hand('sw 2 1');
    await until(isPressed('[data-slot="1"]'));
    pedal.hand('knob 4 0.95');
    await until(`${text('k4')}.startsWith('Fade')`);
    await nav('settings');
    await ev("(()=>{const x=document.querySelector('[data-sens=vestige]');x.value=4;x.dispatchEvent(new Event('input',{bubbles:true}))})()");
    ok('sensitivity', await has('+4 dB'));
    pedal.hand('input 0.3');
    ok('meter shows playing', await until("document.body.innerText.includes('detects your playing')"));
    await shot('meter');
    pedal.hand('input 0');
    ok('... and silence', await until("document.body.innerText.includes('Too quiet for')"));
    await click('[data-inst=guitar]');
    ok('guitar waits', await has('Restart the pedal to switch to guitar'));
    await shot('settings');
    await size(390, 844);
    ok('settings fit a phone', !(await wide()));
    await shot('settings-phone');
    await nav('editor');
    ok('editor fits a phone', !(await wide()));
    await shot('phone');
    await size(1100, 900);
  },
  undo: async () => {
    // a preset that differs from Preset 0, for the steps below
    await open();
    await click('[data-ex="2"]');
    await click('[data-save="1"]');
    await answered();
    await open();
    const back = async () => {
      await click('[data-act="back"]');
      await answered();
    };
    // "Saved" on a button is gone after a moment
    const settled = async () => {
      await answered();
      await until("!document.querySelector('.snds').innerText.includes('Saved')");
    };
    const all = () =>
      ev("[...document.querySelectorAll('[data-row] .val')].map(v=>v.innerText).join(' | ')+document.querySelector('.snds').innerText");
    ok('nothing to undo after connecting', await disabled('[data-act="back"]'));
    await click('[data-slot="0"]');
    await click('[data-snd="0"]');
    await drag(0, 30);
    await answered();
    const trail = [await all()];
    const doing: [string, () => Promise<unknown>][] = [
      ['knob', () => drag(0, 50)],
      ['same knob again', () => drag(0, -30)],
      ['switch', () => click('[data-row="s0"]').then(() => ev("document.querySelector('[data-set][aria-pressed=false]').click()"))],
      ['example', () => click('[data-ex="1"]')],
      ['knob in the example', () => drag(5, -40)],
      ['preset', () => click('[data-snd="1"]')],
      ['knob in the preset', () => drag(2, -35)],
      ['preset overwritten', () => click('[data-save="1"]').then(() => click('[data-save="1"]')).then(() => settled())],
      ['current', () => click('[data-snd="0"]')],
      ['module switch', () => click('[data-slot="2"]')],
    ];
    for (const [, f] of doing) {
      await f();
      await answered();
      trail.push(await all());
    }
    for (let i = doing.length; i > 0; i--) {
      if (i % 2) await back();
      else {
        await ev("dispatchEvent(new KeyboardEvent('keydown',{key:'z',ctrlKey:true,cancelable:true}))");
        await answered();
      }
      const now = await all();
      ok(`undo: ${doing[i - 1][0]}${now === trail[i - 1] ? '' : ` ${trail[i - 1]} <> ${now}`}`, now === trail[i - 1] && trail[i] !== trail[i - 1]);
    }
    await click('[data-snd="1"]');
    await answered();
    const kept = await all();
    await open();
    await click('[data-snd="1"]');
    await answered();
    const after = await all();
    ok('the overwritten preset is back on the pedal' + (after === kept ? '' : ` ${kept} <> ${after}`), after === kept);
    await click('[data-snd="0"]');
    await shot('undo');
  },
  touch: async () => {
    await size(390, 844);
    await cmd('Emulation.setTouchEmulationEnabled', { enabled: true });
    await open();
    ok('nothing covers the pedal at first', !(await ev("!!document.querySelector('.focus')")));
    await shot('phone-start');
    const tap = async (q: string) => {
      await ev(`document.querySelector('${q}').scrollIntoView({block:'center'})`);
      await atRest(q);
      await ev("window.tapped=false;addEventListener('click',()=>window.tapped=true,{capture:true,once:true})");
      const b = await ev(`(()=>{const r=document.querySelector('${q}').getBoundingClientRect();return {x:r.x+r.width/2,y:r.y+r.height/2}})()`);
      await cmd('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [b] });
      await cmd('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
      await until('window.tapped'); // the click comes after the finger has left
      await atRest(q);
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
      await atRest(q);
      const b = await ev(`(()=>{const r=document.querySelector('${q}').getBoundingClientRect();return {x:r.x+r.width/2,y:r.y+r.height/2}})()`);
      await cmd('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [b] });
      for (let d = 15; d <= 120; d += 15) {
        await cmd('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x: b.x, y: b.y - d }] });
        await sleep(16);
      }
      const y = await ev('scrollY');
      await cmd('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
      await atRest(q); // the page may still be gliding
      return y;
    };
    const turned = () => ev(`document.querySelector('.pedal [data-k="1"]').ariaValueNow`), still = await turned();
    ok('swiping over a switch scrolls the page', (await swipe('.pedal [data-sw="1"]')) > 50);
    ok('swiping over a label scrolls and turns nothing', (await swipe('.pedal [data-k="1"] text')) > 50 && (await turned()) === still);
    const moved = await swipe('.pedal [data-k="1"] .grip');
    ok(`swiping on a knob turns it (page ${moved}, knob ${still} > ${await turned()})`, moved === 0 && (await turned()) !== still);
    await cmd('Emulation.setTouchEmulationEnabled', { enabled: false });
    await size(1100, 900);
  },
  backup: async () => {
    await open('#firmware');
    await answered();
    await ev('(()=>{window.saved=null;const o=URL.createObjectURL;URL.createObjectURL=(b)=>{b.text().then((t)=>window.saved=t);return o(b)}})()');
    await click('[data-act="backup"]');
    ok('backup saved', (await until('!!window.saved')) && (await has('Backup saved as nitrotron3-')));
    await shot('firmware');
    await nav('editor');
    await click('[data-slot="0"]');
    await click('[data-ex="0"]');
    await click('[data-save="2"]');
    await click('[data-save="2"]');
    await answered();
    await nav('firmware');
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
  },
  update: async () => {
    await simulateBootloader();
    await go('#firmware');
    await shot('firmware-alone');
    const release = JSON.parse(await Deno.readTextFile(new URL('../public/firmware/manifest.json', import.meta.url))).firmware[0];
    ok('offers the newest version', (await has(release.version)) && (await has(release.changes[0])) && !(await disabled('[data-act="update"]')));
    await click('[data-act="update"]');
    ok('loads it', await until(`document.querySelector('h2').innerText==='Update to ${release.version}'`));
    await ev('window.bootAt=0');
    ok('the released firmware can be installed', await until(installed(release.version), 60000));
    await shot('update-release');
    await go('#firmware');
    await file('firmware', 'beta.bin', 'fakeFirmware()');
    await ev('window.boot=new FakeBootloader({failAt:20});window.bootAt=0');
    ok('a stopped update says so', await until("document.querySelector('[data-step=install] h3')?.innerText==='The update stopped'"));
    await shot('update-stopped');
    await ev('window.boot=new FakeBootloader()');
    await click('[data-act="again"]');
    ok('... and can be repeated', await until(installed('beta.bin'), 60000));
  },
  'update-file': async () => {
    await simulateBootloader();
    await go('#firmware');
    await ev('window.bootAt=1e12');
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
  },
  'update-pedal': () => updatePedal('with-backup', 1),
  'update-again': () => updatePedal('without-backup', 0),
  labels: async () => {
    pedal.hand('sw 2 0');
    const seen = new Set<string>(), missed: string[] = [];
    let states = 0;
    for (const m of MODULE_IDS) {
      await open();
      await click('[data-slot="0"]');
      await click(`[data-use="${m}"]`);
      // All switch positions with the first two knobs left, at noon and right, inside the page: with the
      // events the editor gets from a click on a switch position and from the arrow keys on a knob.
      const found: { states: number; bad: string[]; missed: string[] } = await ev(`(async()=>{
        const one=(q)=>document.querySelector(q),tick=()=>new Promise(r=>setTimeout(r));
        const click=async(q)=>{one(q).dispatchEvent(new MouseEvent('click',{bubbles:true}));await tick()};
        const arrows=async(i,key,n)=>{for(let j=0;j<n;j++)one('.pedal [data-k="'+i+'"]').dispatchEvent(new KeyboardEvent('keydown',{key,bubbles:true,cancelable:true}));await tick()};
        const bad=[],missed=[];let states=0;
        for(let a=0;a<3;a++)for(let b=0;b<3;b++){
          for(const [i,p] of [[0,a],[1,b]]){await click('.pedal [data-opt="'+i+','+p+'"]');await click('.pedal [data-opt="'+i+','+p+'"]')}
          for(const at of [0,50,100]){
            for(const i of [0,1]){if(at===50)await arrows(i,'ArrowUp',20);else await arrows(i,at?'ArrowUp':'ArrowDown',40)}
            states++;
            const out=[];if(/undefined|NaN/.test(one('main').innerHTML))out.push('undefined');
            document.querySelectorAll('.pedal [data-k],.pedal [data-sw]').forEach(g=>{const r=g.querySelector('rect').getBoundingClientRect(),t=[...g.querySelectorAll('text')].filter(t=>t.textContent).map(t=>[t.textContent,t.getBoundingClientRect()]);
            t.forEach(([n,p])=>{if(p.left<r.left-1||p.right>r.right+1)out.push(n+' too wide')});
            for(let i=0;i<t.length;i++)for(let j=i+1;j<t.length;j++){const A=t[i][1],B=t[j][1];if(A.left<B.right-1&&B.left<A.right-1&&A.top<B.bottom-6&&B.top<A.bottom-6)out.push(t[i][0]+' overlaps '+t[j][0])}});
            if(out.length)bad.push(a+''+b+': '+out.join(', '));
            const got=[0,1].map(i=>one('.pedal [data-k="'+i+'"]').getAttribute('aria-valuenow'));
            const sw=[0,1].map(i=>one('.pedal [data-sw="'+i+'"]').getAttribute('aria-label'));
            if(got.some(v=>+v!==at)||!sw[0].includes(', '+['Up','Middle','Down'][a]+',')||!sw[1].includes(', '+['Up','Middle','Down'][b]+','))missed.push(a+''+b+' '+at+': '+got+' '+sw);
          }
        }
        return {states,bad,missed}})()`);
      states += found.states;
      found.bad.forEach((r) => seen.add(`${m} ${r}`));
      missed.push(...found.missed.map((r) => `${m} ${r}`));
      const high = () => ev("document.querySelector('.left').offsetHeight"), rest = await high();
      for (const n of [0, 1, 2]) {
        await click(`[data-ex="${n}"]`);
        await drag(4, 30);
        if ((await high()) !== rest || (await ev("document.querySelector('.exs').offsetHeight")) > 40) seen.add(`${m}: presets jump or wrap`);
      }
      await shot('module-' + m);
    }
    ok('every switch position and knob end was reached ' + missed.slice(0, 3).join(' | '), states === MODULE_IDS.length * 27 && !missed.length);
    ok('labels fit in every switch position ' + [...seen].slice(0, 5).join(' | '), !seen.size);
  },
};

try {
  await size(1100, 900);
  await SECTIONS[only!]();
} catch (e) {
  ok(`${only} stopped: ${(e as Error).stack}`, false);
}
ok('no errors ' + errors.slice(0, 5).join(' | '), !errors.length);
await stop();
await pedal.stop();
await server.shutdown();
await Deno.remove(flash).catch(() => {});
console.log(bad ? `${bad} FAILED` : 'ALL OK');
Deno.exit(bad ? 1 : 0);
