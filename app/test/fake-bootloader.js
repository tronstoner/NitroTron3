// A Daisy bootloader for tests: the part of WebUSB + DfuSe the editor uses. Plain script, so the
// browser test can put it into the page. Behaves like flash memory: written only where erased.
globalThis.FakeBootloader = class {
  constructor({ map = '@External Flash /0x90000000/2048*4Kg', failAt = -1 } = {}) {
    Object.assign(this, { vendorId: 0x0483, productId: 0xdf11, opened: false, map, failAt, state: 2, status: 0, address: 0, writes: 0, started: null });
    this.memory = new Uint8Array(0x100000).fill(0x55);       // from 0x90000000: old contents
    const alternate = { alternateSetting: 0, interfaceClass: 0xfe, interfaceSubclass: 1, interfaceProtocol: 2, interfaceName: null };
    const intf = { interfaceNumber: 0, alternates: [alternate], alternate, claimed: false };
    this.configurations = [{ configurationValue: 1, interfaces: [intf] }];
    this.configuration = null;
  }
  async open() { this.opened = true; }
  async close() { this.opened = false; }
  async selectConfiguration() { this.configuration = this.configurations[0]; }
  async claimInterface() { this.configuration.interfaces[0].claimed = true; }
  async selectAlternateInterface() {}
  async controlTransferOut(s, data) {
    if (this.started !== null) throw new Error('The device was disconnected.');
    const d = data ? new Uint8Array(data.buffer ?? data) : new Uint8Array();
    if (s.request === 4) { this.state = 2; this.status = 0; }
    if (s.request === 6) this.state = 2;
    if (s.request === 1) {
      if (this.state !== 2 && this.state !== 5) throw new Error('stalled in state ' + this.state);
      const v = new DataView(d.buffer, d.byteOffset);
      if (d.length === 0) { this.state = 7; this.leave = true; }
      else if (s.value === 0) {
        const a = v.getUint32(1, true);
        if (d[0] === 0x21) this.address = a;
        if (d[0] === 0x41) { if (a % 4096) throw new Error('not a sector'); this.memory.fill(0xff, a - 0x90000000, a - 0x90000000 + 4096); }
        this.state = 4;
      } else {
        const at = this.address - 0x90000000 + (s.value - 2) * d.length;
        if (++this.writes === this.failAt) throw new Error('The device was disconnected.');
        d.forEach((b, i) => { this.memory[at + i] &= b; });
        this.state = 4;
      }
    }
    return { status: 'ok', bytesWritten: d.length };
  }
  async controlTransferIn(s, length) {
    const answer = (bytes) => ({ status: 'ok', data: new DataView(Uint8Array.from(bytes.slice(0, length)).buffer) });
    if (s.requestType === 'standard') {
      const type = s.value >> 8, index = s.value & 255;
      if (type === 2) return answer([9, 2, 27, 0, 1, 1, 0, 0x80, 50, 9, 4, 0, 0, 0, 0xfe, 1, 2, 4, 9, 0x21, 0x0b, 255, 0, 0, 4, 0x1a, 1]);   // wTransferSize 1024
      if (type === 3 && index === 4) return answer([2 + 2 * this.map.length, 3, ...[...this.map].flatMap((c) => [c.charCodeAt(0), 0])]);
    }
    if (s.request === 5) return answer([this.state]);
    if (s.request === 3) {
      if (this.leave) { this.started = this.address; this.leave = false; return answer([0, 0, 0, 0, 7, 0]); }
      if (this.started !== null) throw new Error('The device was disconnected.');
      const now = this.state;
      if (now === 4) this.state = 5;
      return answer([this.status, 0, 0, 0, now, 0]);
    }
    return { status: 'stall' };
  }
};
/** Something that looks like a firmware of `size` bytes. */
globalThis.fakeFirmware = (size = 200000) => {
  const b = new Uint8Array(size);
  for (let i = 0; i < size; i++) b[i] = (i * 31 + (i >> 8)) & 255;
  const v = new DataView(b.buffer);
  v.setUint32(0, 0x20020000, true); v.setUint32(4, 0x24001235, true);
  b.set(new TextEncoder().encode('BUILD unified %s'), 5000);
  return b.buffer;
};
