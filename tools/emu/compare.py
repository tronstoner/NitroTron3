#!/usr/bin/env python3
"""Run a module's real firmware code (ARM machine code from two ELFs) in an
emulator: same notes, same knobs, count instructions, compare the audio.

    python3 -m venv <dir> && <dir>/bin/pip install unicorn pyelftools numpy
    <dir>/bin/python tools/emu/compare.py chronotron3.elf unified.elf vestige [seconds]

chronotron3.elf = `make PEDAL=chronotron3` (static modules), unified.elf =
`make PEDAL=unified SLOTS=<module>,...`. Modules: vestige, mnemonic, sprawl.

Reports per scenario: instructions per 1 ms audio block (mean / 99.9 % / peak) in
both, the deepest stack of Controls and Process, and whether the output is
bit-identical. LIMITS: counts instructions, not cycles: no caches, no memory
wait states, no interrupts.
"""
import sys, subprocess, random, math, struct
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from elftools.elf.elffile import ELFFile
from unicorn import *
from unicorn.arm_const import *

RET, STACK = 0x24078000, 0x20020000
IN, WET = 0x24079000, 0x24079200
CS, FOOT = 0x2407A000, 0x2407A100      # our own ControlSurface: vtable Knob / Switch / Foot -> stubs below
SR = 48000

class Fw:
    def __init__(s, path):
        # Not the emulator's Cortex-M7: it has no double precision, the pedal does.
        s.uc = uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        uc.ctl_set_cpu_model(UC_CPU_ARM_MAX)
        for a, n in ((0x20000000, 0x20000), (0x24000000, 0x80000), (0x30000000, 0x48000), (0xC0000000, 0x4000000)):
            uc.mem_map(a, n)
        e = ELFFile(open(path, "rb"))
        for sec in e.iter_sections():
            if sec["sh_flags"] & 2 and sec["sh_type"] == "SHT_PROGBITS" and sec["sh_size"]:
                uc.mem_write(sec["sh_addr"], sec.data())
        s.sym = {}
        for l in subprocess.run(["arm-none-eabi-nm", "-C", path], capture_output=True, text=True).stdout.splitlines():
            p = l.split(maxsplit=2)
            if len(p) == 3: s.sym.setdefault(p[2], int(p[0], 16))
        uc.reg_write(UC_ARM_REG_C1_C0_2, 0xF << 20); uc.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
        uc.reg_write(UC_ARM_REG_FPSCR, 1 << 24)                 # flush to zero, as the shells set it
        s.count = 0; s.size = {}; s.knob = [.5] * 6; s.sw = [0, 0, 0]; s.fs = [(False, 0, 0)] * 2
        uc.hook_add(UC_HOOK_BLOCK, s._block)
        stub = CS + 0x40
        uc.mem_write(CS, struct.pack("<4I", CS + 4, stub | 1, stub + 16 | 1, stub + 32 | 1))
        uc.mem_write(stub, b"\x70\x47" * 24)                    # bx lr
        for a, h in ((stub, s._knob), (stub + 16, s._sw), (stub + 32, s._foot)):
            uc.hook_add(UC_HOOK_CODE, h, begin=a, end=a + 1)
    def _block(s, uc, a, size, _):
        n = s.size.get((a, size))
        if n is None:
            b = uc.mem_read(a, size); i = n = 0
            while i < size: i += 4 if b[i + 1] >= 0xE8 else 2; n += 1
            s.size[(a, size)] = n
        s.count += n
    def _knob(s, uc, *_):
        uc.reg_write(UC_ARM_REG_S0, struct.unpack("<I", struct.pack("<f", s.knob[uc.reg_read(UC_ARM_REG_R1)]))[0])
    def _sw(s, uc, *_): uc.reg_write(UC_ARM_REG_R0, s.sw[uc.reg_read(UC_ARM_REG_R1)])
    def _foot(s, uc, *_): uc.reg_write(UC_ARM_REG_R0, FOOT + 16 * uc.reg_read(UC_ARM_REG_R1))
    def foot(s, n, down, now):                                  # FootswitchEvent, once per 10 ms tick
        was, held, edge = s.fs[n]
        if down != was: edge = now
        s.fs[n] = (down, held, edge)
        s.uc.mem_write(FOOT + 16 * n, struct.pack("<4B2I", down, down and not was, was and not down, 0, now - edge if down else 0, edge))
    def call(s, addr, *r, f0=None):
        uc = s.uc
        for reg, v in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3), r): uc.reg_write(reg, v)
        if f0 is not None: uc.reg_write(UC_ARM_REG_S0, struct.unpack("<I", struct.pack("<f", f0))[0])
        uc.reg_write(UC_ARM_REG_SP, STACK); uc.reg_write(UC_ARM_REG_LR, RET | 1)
        s.count = 0
        try: uc.emu_start(addr | 1, RET)
        except UcError as e:
            raise RuntimeError(f"{e} at {uc.reg_read(UC_ARM_REG_PC):#x} (calling {addr:#x})") from None
        if uc.reg_read(UC_ARM_REG_PC) & ~1 != RET: raise RuntimeError("did not return")
        return uc.reg_read(UC_ARM_REG_R0)
    def fn(s, cls, sig):
        c = [v for k, v in s.sym.items() if k.endswith(f"{cls}::{sig}") and "thunk" not in k]
        assert len(c) == 1, (cls, sig, c); return c[0]
    def word(s, a): return struct.unpack("<I", s.uc.mem_read(a, 4))[0]

def load(path, mod):
    f = Fw(path); cls = mod.capitalize()
    for k, v in sorted(f.sym.items(), key=lambda x: x[1]):      # static constructors of the pedal's own code
        if k.startswith("_GLOBAL__sub_I") and any(t in k for t in ("GridQuantize", "_hw", "main")): f.call(v)
    if mod in f.sym: this = f.sym[mod]
    else:
        this = (f.sym["g_arena"] + 31) & ~31
        f.call(f.word(f.sym[f"k{cls}Info"] + 8), this)
    f.call(f.fn(cls, "Init(float)"), this, f0=float(SR))
    act = [v for k, v in f.sym.items() if k.endswith(f"{cls}::Activate()")]
    if act: f.call(act[0], this)
    f.this = this
    f.proc = f.fn(cls, "Process(float const*, float*, unsigned int)")
    f.ctl = f.fn(cls, "Controls(ControlSurface const&, daisy::Led&, daisy::Led&)")
    pre = [v for k, v in f.sym.items() if k.endswith(f"{cls}::PreProcess(float*, unsigned int)")]
    f.pre = pre[0] if pre else None
    return f

def strings(seconds, busy):                                     # plucked strings, no sines
    r = random.Random(4); n = int(SR * seconds); out = np.zeros(n + SR * 3)
    t = 0.0
    while t < seconds:
        hz = r.choice([41.2, 55, 73.4, 98, 110, 146.8, 196]); p = int(SR / hz)
        d = [r.uniform(-1, 1) for _ in range(p)]; y = np.empty(SR * 2); last = 0.
        for i in range(len(y)):
            v = d[i % p]; last += .5 * (v - last); d[i % p] = last * .997; y[i] = v
        a = int(t * SR); out[a:a + len(y)] += y * r.choice([.04, .1, .15]); t += busy * r.choice([.5, 1, 1.5])
    out[:n] *= (np.arange(n) % int(SR * 2.6)) < SR * 1.7              # phrases with rests (vestige captures them)
    return out[:n].astype("<f4")

def run(job):
    ref, uni, mod, name, k, sw, sec = job
    x = strings(sec, .22); res = []; outs = []
    for path in (ref, uni):
        f = load(path, mod); f.knob, f.sw = list(k), list(sw); uc = f.uc
        paint = b"\xC5" * 16384; stack = [0, 0]; cnt = []; ctl = []; out = []
        def deepest(i):
            m = bytes(uc.mem_read(STACK - 16384, 16384)); n = 16384 - next((j for j, b in enumerate(m) if b != 0xC5), 16384)
            stack[i] = max(stack[i], n); uc.mem_write(STACK - 16384, paint)
        uc.mem_write(STACK - 16384, paint)
        for b in range(len(x) // 48):
            if b % 10 == 0:
                uc.mem_write(f.sym["uwTick"], struct.pack("<I", 1000 + b))
                deepest(1)
                f.foot(0, False, 1000 + b); f.foot(1, mod == "vestige" and 100 <= b < 160, 1000 + b)   # vestige starts off: FS2 tap
                f.call(f.ctl, f.this, CS, f.sym["led1"], f.sym["led1"]); ctl.append(f.count); deepest(0)
            uc.mem_write(IN, x[b * 48:b * 48 + 48].tobytes()); n = 0
            if f.pre: f.call(f.pre, f.this, IN, 48); n += f.count
            f.call(f.proc, f.this, IN, WET, 48); n += f.count; cnt.append(n)
            if b % 25 == 0: deepest(1)
            out.append(bytes(uc.mem_read(WET, 192)))
        deepest(1); outs.append(b"".join(out)); res.append((np.array(cnt), max(ctl), stack))
    w = np.frombuffer(outs[0], "<f4")
    return name, res, outs[0] == outs[1], float(np.sqrt(np.mean(w * w)))

SCEN = {
 "vestige": [("two loops + rhythm", (.8, .75, .9, .2, .5, .9), (1, 0)), ("two loops + errors, double", (.95, .7, .95, .8, .3, .9), (1, 1)),
             ("two loops + degrade, half", (.05, .3, .05, .1, .6, .9), (1, 1)), ("one loop + shutter", (.5, .65, .9, .8, .4, .9), (0, 2)),
             ("freeze + rhythm", (.8, .6, .85, .8, .5, .9), (2, 0)), ("freeze + errors", (.1, .4, .9, .1, .5, .9), (2, 1))],
 "mnemonic": [("phaser, tape, feedback", (.4, .6, .2, .9, .8, .9), (0, 0)), ("two lines, reverb", (.6, .5, .8, .1, .1, .9), (1, 1)),
              ("PLL, BBD", (.5, .4, .7, .1, .75, .9), (0, 2)), ("flanger, reverb", (.5, .6, .9, .8, .05, .9), (2, 0))],
 "sprawl": [("cloud, tape, reverb", (.6, .85, .1, .9, .1, .9), (1, 1)), ("glitch, fold, feedback", (.7, .6, .95, .9, .85, .9), (0, 0)),
            ("shift, ring", (.8, .3, .8, .8, .8, .9), (2, 2)), ("BBD, cloud, reverb", (.4, .9, .05, .05, .05, .9), (1, 1))]}

if __name__ == "__main__":
    ref, uni, mod = sys.argv[1:4]; sec = float(sys.argv[4]) if len(sys.argv) > 4 else 8.
    bad = 0
    print(f"{mod}: instructions per 1 ms block, source pedal -> unified ({sec:g} s each)")
    with ProcessPoolExecutor(6) as ex:
        for name, ((a, ca, sa), (b, cb, sb)), same, rms in ex.map(run, [(ref, uni, mod, *s, sec) for s in SCEN[mod]]):
            q = lambda v: (int(v.mean()), int(np.percentile(v, 99.9)), int(v.max()))
            A, B = q(a), q(b); d = [f"{100 * (y / x - 1):+.1f} %" for x, y in zip(A, B)]
            bad += not same or rms < 1e-4                       # silent = nothing was compared
            print(f"  {name:28s} mean {A[0]} -> {B[0]} ({d[0]})  99.9% {A[1]} -> {B[1]} ({d[1]})  peak {A[2]} -> {B[2]} ({d[2]})")
            print(f"  {'':28s} controls {ca} -> {cb}  stack controls/audio {sa} -> {sb}  output {'SILENT, invalid' if rms < 1e-4 else 'identical' if same else 'DIFFERS'}, rms {rms:.4f}")
    sys.exit(bad > 0)
