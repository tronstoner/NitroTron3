// A pedal on this computer: the unified firmware itself, built by
// tools/virtual-pedal.sh, connected to the editor over a web socket at /pedal.
// Tests move its physical controls with hand().
const repo = new URL('../', import.meta.url).pathname;

export class VirtualPedal {
  private child: Deno.ChildProcess | null = null;
  private input: WritableStreamDefaultWriter<Uint8Array> | null = null;
  private socket: WebSocket | null = null;
  private over = false;
  private hands = '';
  /** 'restart' | 'update': how it stopped last */ last = '';

  private constructor(private program: string, private flash: string) {}
  static async create(flash: string) {
    const b = await new Deno.Command('tools/virtual-pedal.sh', { cwd: repo, stderr: 'inherit' }).output();
    if (!b.success) throw new Error('The firmware does not build for this computer.');
    const p = new VirtualPedal(repo + new TextDecoder().decode(b.stdout).trim(), flash);
    p.run();
    return p;
  }
  private async run() {
    while (!this.over) {
      const child = new Deno.Command(this.program, { args: [this.flash], stdin: 'piped', stdout: 'piped', stderr: 'inherit' }).spawn();
      this.child = child;
      this.input = child.stdin.getWriter();
      if (this.hands) this.write(this.hands);
      const decode = new TextDecoder();
      for await (const d of child.stdout) if (this.socket?.readyState === 1) this.socket.send(decode.decode(d, { stream: true }));
      this.last = (await child.status).code === 11 ? 'update' : 'restart';
      this.input = null;
      this.socket?.close();
      await new Promise((r) => setTimeout(r, this.over ? 0 : 700)); // a pedal needs a moment, too
    }
  }
  private write(t: string) {
    this.input?.write(new TextEncoder().encode(t)).catch(() => {});
  }
  /** Moves a control of the pedal, e.g. 'knob 0 0.5'; see tools/host/virtual_pedal.cpp. They stay there over a restart. */
  hand(what: string) {
    this.hands += `!${what}\n`;
    this.write(`!${what}\n`);
  }
  connect(r: Request) {
    const { socket, response } = Deno.upgradeWebSocket(r);
    socket.onopen = () => {
      this.socket?.close();
      this.socket = socket;
      if (!this.input) socket.close();
    };
    socket.onmessage = (m) => this.write(m.data);
    return response;
  }
  async stop() {
    this.over = true;
    try {
      this.child?.kill();
    } catch { /* already gone */ }
    await this.child?.status;
  }
}
