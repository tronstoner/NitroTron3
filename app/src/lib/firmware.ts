// New firmware for the pedal: over USB to the Daisy bootloader (DFU), which is
// waiting after "update" or after holding both footswitches for 2 seconds. The
// bootloader itself is never written, so a failed update can be repeated.
import { dfu } from '../vendor/dfu.js';
import { dfuse } from '../vendor/dfuse.js';

const USB = { vendorId: 0x0483, productId: 0xdf11 };
/** Where the firmware lives; the sounds are stored right below it and are not touched. */
export const FLASH_ADDRESS = 0x90040000;
/** The bootloader copies it into this much memory. */
const MAX_SIZE = 480 * 1024;

export interface Release {
  version: string;
  file: string;
  sha256: string; /** ISO */
  date: string;
  changes: string[];
}

/** Newest first; empty = nothing released yet. */
export async function releases(): Promise<Release[]> {
  const r = await fetch('firmware/manifest.json', { cache: 'no-cache' });
  if (!r.ok) throw new Error('The list of versions could not be loaded.');
  return (await r.json()).firmware;
}
export async function download(r: Release): Promise<ArrayBuffer> {
  const answer = await fetch('firmware/' + r.file, { cache: 'no-cache' });
  if (!answer.ok) throw new Error('The firmware could not be loaded.');
  const data = await answer.arrayBuffer();
  const sum = Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', data)), (b) => b.toString(16).padStart(2, '0')).join('');
  if (sum !== r.sha256) throw new Error('The firmware was damaged on the way here. Try again.');
  return data;
}

/** '' = this is a firmware for this pedal and editor, else why not. */
export function problemWith(data: ArrayBuffer): string {
  if (data.byteLength < 4096 || data.byteLength > MAX_SIZE) return 'This file is not a firmware for this pedal.';
  const v = new DataView(data), stack = v.getUint32(0, true), start = v.getUint32(4, true);
  if (stack < 0x20000000 || stack > 0x20020000 || start < 0x24000000 || start >= 0x24000000 + MAX_SIZE) {
    return 'This file is not a firmware for this pedal.';
  }
  const mark = new TextEncoder().encode('BUILD unified '), b = new Uint8Array(data);
  for (let i = b.indexOf(mark[0]); i >= 0; i = b.indexOf(mark[0], i + 1)) if (mark.every((c, k) => b[i + k] === c)) return '';
  return 'This firmware does not work with this editor.';
}

// deno-lint-ignore no-explicit-any
type UsbDevice = any;
const webUsb = () => (navigator as unknown as { usb?: UsbDevice }).usb;
export const updateSupported = () => !!webUsb();
/** The waiting bootloader: one the player chose before, else null. */
export const knownBootloader = async (): Promise<UsbDevice | null> =>
  (await webUsb()?.getDevices())?.find((d: UsbDevice) => d.vendorId === USB.vendorId && d.productId === USB.productId) ?? null;
/** Asks the player; null = none chosen. Only after a click. */
export async function askBootloader(): Promise<UsbDevice | null> {
  try {
    return await webUsb().requestDevice({ filters: [USB] });
  } catch (e) {
    if ((e as Error).name === 'NotFoundError') return null;
    throw e;
  }
}

/** Writes the firmware; the pedal starts it at the end. progress: 0..1. */
export async function flash(usb: UsbDevice, data: ArrayBuffer, progress: (p: number) => void) {
  const bad = problemWith(data);
  if (bad) throw new Error(bad);
  const all = dfu.findDeviceDfuInterfaces(usb);
  if (!all.length) throw new Error('The pedal is not in update mode.');
  await names(usb, all);
  const writable = all.find((s: { name: string | null }) => {
    try {
      return !!new dfuse.Device(usb, s).getSegment(FLASH_ADDRESS)?.writable;
    } catch {
      return false;
    }
  });
  if (!writable) {
    throw new Error(
      'This is the update mode of the chip, not of the pedal. Switch the pedal off and on, hold both footswitches for 2 seconds, then click "Try again". A new pedal needs the Daisy bootloader first: see INSTALL.md on GitHub.',
    );
  }
  const device = new dfuse.Device(usb, writable);
  let step = 0, leaving = false; // erasing, then writing
  device.logDebug = device.logWarning = () => {};
  device.logInfo = (m: string) => {
    if (m.startsWith('Copying')) step = 1;
    if (m.startsWith('Manifesting')) leaving = true;
  };
  device.logError = () => {};
  device.logProgress = (done: number, total: number) => {
    if (total) progress(step === 0 ? (0.3 * done) / total : 0.3 + (0.7 * done) / total);
  };
  device.startAddress = FLASH_ADDRESS;
  try {
    await device.open();
    if ((await device.getStatus()).state === dfu.dfuERROR) await device.clearStatus();
    await device.do_download(await transferSize(device), data, false);
  } catch (e) {
    // the pedal is gone as soon as it starts the new firmware
    if (!leaving) throw new Error('Your pedal is not damaged. Hold both footswitches for 2 seconds, then click "Try again".', { cause: e });
  } finally {
    await device.close();
  }
  progress(1);
}
/** Chrome does not always know the names (= the memory map) before the first opening. */
async function names(usb: UsbDevice, all: UsbDevice[]) {
  if (all.every((s) => s.name)) return;
  const d = new dfu.Device(usb, all[0]);
  await usb.open();
  await usb.selectConfiguration(1);
  const map = await d.readInterfaceNames();
  await d.close();
  for (const s of all) s.name ??= map[s.configuration.configurationValue][s.interface.interfaceNumber][s.alternate.alternateSetting];
}
async function transferSize(device: UsbDevice): Promise<number> {
  try {
    const c = dfu.parseConfigurationDescriptor(await device.readConfigurationDescriptor(0));
    // deno-lint-ignore no-explicit-any
    return c.descriptors.find((d: any) => d.bDescriptorType === 0x21 && d.wTransferSize)?.wTransferSize ?? 1024;
  } catch {
    return 1024;
  }
}
