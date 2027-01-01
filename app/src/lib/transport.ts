// Ways to reach a pedal. The browser asks the player once per pedal; after that
// it may be opened again without asking, e.g. after a restart.
import type { Transport } from './link.ts';

/** libDaisy's USB serial port. */
const USB = { usbVendorId: 0x0483, usbProductId: 0x5740 };

interface Port extends EventTarget {
  open(o: { baudRate: number }): Promise<void>;
  close(): Promise<void>;
  readable: ReadableStream<Uint8Array> | null;
  writable: WritableStream<Uint8Array> | null;
}
interface Serial extends EventTarget {
  requestPort(o: { filters: (typeof USB)[] }): Promise<Port>;
  getPorts(): Promise<Port[]>;
}
const serial = () => (navigator as unknown as { serial?: Serial }).serial;

async function open(port: Port): Promise<Transport> {
  await port.open({ baudRate: 115200 });
  const reader = port.readable!.getReader(), writer = port.writable!.getWriter(), encode = new TextEncoder(), decode = new TextDecoder();
  let closed = false;
  const t: Transport = {
    onText: () => {},
    onClose: () => {},
    send: (text) => {
      writer.write(encode.encode(text)).catch(end);
    },
    close: () => end(),
  };
  async function end() {
    if (closed) return;
    closed = true;
    t.onClose();
    await reader.cancel().catch(() => {});
    reader.releaseLock();
    await writer.abort().catch(() => {});
    writer.releaseLock();
    await port.close().catch(() => {});
  }
  (async () => {
    try {
      for (;;) {
        const { value, done } = await reader.read();
        if (done) break;
        t.onText(decode.decode(value, { stream: true }));
      }
    } catch { /* unplugged */ }
    end();
  })();
  return t;
}

export interface Finder {
  /** Calls back when a pedal is plugged in that may be opened without asking. */ onPlugged(back: () => void): void;
  /** Asks the player; null = they chose none. */ ask(): Promise<Transport | null>;
  /** A pedal that may be opened without asking; null = none there. */ known(): Promise<Transport | null>;
}
const serialFinder: Finder = {
  onPlugged: (back) => serial()?.addEventListener('connect', back),
  async ask() {
    try {
      return await open(await serial()!.requestPort({ filters: [USB] }));
    } catch (e) {
      if ((e as Error).name === 'NotFoundError') return null;
      throw new Error('The pedal is used by another program or another tab.');
    }
  },
  async known() {
    for (const p of (await serial()?.getPorts()) ?? []) {
      try {
        return await open(p);
      } catch { /* in use, or not there */ }
    }
    return null;
  },
};

// ---- Android: most phones have no serial ports for the browser, but it may talk to the USB
// device itself. The pedal is a CDC device: one interface for control, one for data. ----
// deno-lint-ignore no-explicit-any
type UsbDevice = any;
const webUsb = () => (navigator as unknown as { usb?: EventTarget & UsbDevice }).usb;
const isPedal = (d: UsbDevice) => d.vendorId === USB.usbVendorId && d.productId === USB.usbProductId;

async function openDevice(device: UsbDevice): Promise<Transport> {
  await device.open();
  try {
    if (!device.configuration) await device.selectConfiguration(1);
    const all = device.configuration.interfaces, of = (c: number) => all.find((i: UsbDevice) => i.alternates[0].interfaceClass === c);
    const control = of(2), data = of(10);
    if (!control || !data) throw new Error('This is not a NitroTron3.');
    await device.claimInterface(control.interfaceNumber);
    await device.claimInterface(data.interfaceNumber);
    // "a program is listening"
    await device.controlTransferOut({ requestType: 'class', recipient: 'interface', request: 0x22, value: 1, index: control.interfaceNumber });
    const point = (d: string) => data.alternates[0].endpoints.find((e: UsbDevice) => e.direction === d);
    const from = point('in'), to = point('out'), encode = new TextEncoder(), decode = new TextDecoder();
    let closed = false, sending = Promise.resolve();
    const t: Transport = {
      onText: () => {},
      onClose: () => {},
      send: (text) => {
        sending = sending.then(() => device.transferOut(to.endpointNumber, encode.encode(text))).then(() => {}).catch(end);
      },
      close: () => end(),
    };
    async function end() {
      if (closed) return;
      closed = true;
      t.onClose();
      await device.close().catch(() => {});
    }
    (async () => {
      try {
        while (!closed) {
          // one packet at a time: a longer request would wait for a short packet
          const r = await device.transferIn(from.endpointNumber, from.packetSize);
          if (r.status === 'stall') await device.clearHalt('in', from.endpointNumber);
          if (r.data?.byteLength) t.onText(decode.decode(r.data, { stream: true }));
        }
      } catch { /* unplugged */ }
      end();
    })();
    return t;
  } catch (e) {
    await device.close().catch(() => {});
    throw e;
  }
}
const deviceFinder: Finder = {
  onPlugged: (back) => webUsb().addEventListener('connect', (e: Event & { device?: UsbDevice }) => isPedal(e.device) && back()),
  async ask() {
    let device;
    try {
      device = await webUsb().requestDevice({ filters: [{ vendorId: USB.usbVendorId, productId: USB.usbProductId }] });
    } catch (e) {
      if ((e as Error).name === 'NotFoundError') return null;
      throw e;
    }
    try {
      return await openDevice(device);
    } catch (e) {
      throw new Error(`This phone does not open the pedal: ${(e as Error).message}`);
    }
  },
  async known() {
    for (const d of (await webUsb().getDevices()).filter(isPedal)) {
      try {
        return await openDevice(d);
      } catch { /* in use, or not there */ }
    }
    return null;
  },
};
const android = () => /Android/.test(navigator.userAgent) && !!webUsb();
export const usb = (): Finder => (android() ? deviceFinder : serialFinder);
export const usbSupported = () => android() || !!serial();

/** The firmware running on this computer (app/virtual.ts), for tests and for trying the editor. */
export const virtual: Finder = {
  onPlugged: () => {},
  ask: () => virtual.known(),
  known: () =>
    new Promise((resolve) => {
      const ws = new WebSocket(new URL('/pedal', location.href).href.replace(/^http/, 'ws'));
      const t: Transport = { onText: () => {}, onClose: () => {}, send: (text) => ws.readyState === 1 && ws.send(text), close: () => ws.close() };
      ws.onopen = () => resolve(t);
      ws.onmessage = (m) => t.onText(m.data);
      ws.onclose = () => {
        t.onClose();
        resolve(null);
      };
    }),
};
