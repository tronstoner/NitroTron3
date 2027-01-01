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
export const usbSupported = () => !!serial();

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
  /** Asks the player; null = they chose none. */ ask(): Promise<Transport | null>;
  /** A pedal that may be opened without asking; null = none there. */ known(): Promise<Transport | null>;
}
export const usb: Finder = {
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

/** The firmware running on this computer (app/virtual.ts), for tests and for trying the editor. */
export const virtual: Finder = {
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
