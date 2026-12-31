// Updating (src/lib/firmware.ts) against a simulated bootloader, and the backup file.
import './fake-bootloader.js';
import { flash, FLASH_ADDRESS, problemWith } from '../src/lib/firmware.ts';
import { fileName, fromFile, presetCount, toFile } from '../src/lib/backup.ts';

// deno-lint-ignore no-explicit-any
const { FakeBootloader, fakeFirmware } = globalThis as any;
const is = (what: string, ok: boolean) => {
  if (!ok) throw new Error(what);
};
const fails = async (p: Promise<unknown>) => {
  try {
    await p;
    return '';
  } catch (e) {
    return (e as Error).message;
  }
};
const AT = FLASH_ADDRESS - 0x90000000;

Deno.test('writes the firmware, starts it, and leaves the sounds below it alone', async () => {
  const b = new FakeBootloader(), data = fakeFirmware(), seen: number[] = [];
  await flash(b, data, (p) => seen.push(p));
  const want = new Uint8Array(data);
  is('content', want.every((v: number, i: number) => b.memory[AT + i] === v));
  is('sounds untouched', b.memory.subarray(0, AT).every((v: number) => v === 0x55));
  is('started', b.started === FLASH_ADDRESS && !b.opened);
  is('progress only rises to 1', seen.at(-1) === 1 && seen.every((p, i) => i === 0 || p >= seen[i - 1]));
});
Deno.test('an interrupted update says so and can be repeated', async () => {
  const b = new FakeBootloader({ failAt: 50 }), data = fakeFirmware();
  is('message', (await fails(flash(b, data, () => {}))).includes('not damaged') && b.started === null);
  b.failAt = -1;
  b.state = 2;
  await flash(b, data, () => {});
  is('second time works', new Uint8Array(data).every((v: number, i: number) => b.memory[AT + i] === v));
});
Deno.test('refuses the update mode of the chip and wrong files', async () => {
  const rom = new FakeBootloader({ map: '@Internal Flash /0x08000000/1*128Kg' });
  is('chip', (await fails(flash(rom, fakeFirmware(), () => {}))).includes('hold both footswitches') && rom.writes === 0);
  const other = new Uint8Array(fakeFirmware().slice(0));
  other.set([88], 5000);
  const random = crypto.getRandomValues(new Uint8Array(60000)).buffer;
  is('other firmware', problemWith(other.buffer).includes('does not work with this editor'));
  is(
    'any file',
    problemWith(random) !== '' && problemWith(new ArrayBuffer(10)) !== '' && problemWith(new ArrayBuffer(600000)) !== '' &&
      problemWith(fakeFirmware()) === '',
  );
});
Deno.test('the firmware built last is accepted', async () => {
  const built = await Deno.readFile(new URL('../../build/NitroTron3.bin', import.meta.url)).catch(() => null);
  if (built && new TextDecoder('latin1').decode(built).includes('BUILD unified')) is('accepted', problemWith(built.slice().buffer) === '');
  const old = await Deno.readFile(new URL('../../docs/updater/firmware/NitroTron3-v0.5.1.bin', import.meta.url));
  is('the old NitroTron3 is not', problemWith(old.slice().buffer) !== '');
});
Deno.test('backup file: there and back, damaged ones refused', () => {
  const sounds = Array.from({ length: 54 }, (_, i) => '00'.repeat(38) + (i === 1 || i === 5 ? '01' : '00') + '01'),
    b = { setup: '00'.repeat(15), sounds };
  const text = toFile(b, 'v1', new Date(2027, 0, 5, 9, 7)), f = fromFile(text);
  is('same', f.setup === b.setup && f.sounds.every((s, i) => s === sounds[i]) && f.firmware === 'v1' && presetCount(f) === 2);
  is('name', fileName(new Date(2027, 0, 5, 9, 7)) === 'nitrotron3-2027-01-05-0907.json');
  for (
    const bad of [
      '',
      '[]',
      '{}',
      'null',
      text.slice(0, 500),
      text.replace('nitrotron3-backup', 'x'),
      text.replace(sounds[7], 'zz'),
      text.replace('"version": 1', '"version": 9'),
    ]
  ) {
    let refused = false;
    try {
      fromFile(bad);
    } catch {
      refused = true;
    }
    is('refused: ' + bad.slice(0, 30), refused);
  }
});
