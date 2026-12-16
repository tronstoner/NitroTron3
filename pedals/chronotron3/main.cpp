// ChronoTron3 — bundle shell.
//
// A curated bundle of three modules (vestige / mnemonic / sprawl) on the shared
// NitroTron3 platform (src/core/). The shell owns: SW3 mode selection (uniform
// across the family), the K6 dry/wet mix, the stored sounds and presets, and the
// both-footswitch gestures (preset mode, bootloader; preset_layer.h). Each active
// module owns everything else on the surface — including single presses of both
// footswitches. Build: `make PEDAL=chronotron3`.

#include "daisy.h"
#include <cstdarg>        // va_list (DiagLine)
#include "daisysp.h"
#include "hothouse.h"

#include "constants.h"          // pedals/chronotron3/  (-Ipedals/chronotron3)
#include "control_surface.h"    // src/core/io          (-Isrc/core/io)
#include "diag_link.h"          // src/core/io: DIAG `?` -> BUILD line
#include "knob_map.h"           // src/core/util        (-Isrc/core/util)
#include "module.h"             // pedals/chronotron3/
#include "preset_layer.h"       // pedals/chronotron3/

#include "modules/vestige.h"
#include "modules/mnemonic.h"
#include "modules/sprawl.h"

#include <math.h>
#include <cstring>   // memcpy (QspiPort)
#include <cstdio>    // snprintf (integer formats only — the sprawl diag lines)

using namespace daisy;
using clevelandmusicco::Hothouse;

// ---------------------------------------------------------------------------
// Sprawl diagnostics over USB serial (observation only). DIAG BUILDS ONLY:
// everything below is gated on CT3_DIAG (constants.h), a constexpr false in the
// shipping firmware, so the emitter block is dead-code eliminated and the
// linker drops these helpers. Build it with `make PEDAL=chronotron3 DIAG=1`.
// newlib-nano has no %f, so floats are fixed-point formatted here, and nan/inf
// are spelled out — that is the whole point of this log. The logger line buffer
// is 128 bytes, and the USB TX is non-blocking, so a snapshot is emitted ONE
// short line per control tick (10 ms) instead of a burst that would be dropped.
// ---------------------------------------------------------------------------
[[maybe_unused]] static const char* F3(float x) {
  static char pool[16][16]; static int pi = 0;
  char* b = pool[pi++ & 15];
  if (x != x) { snprintf(b, 16, "nan"); return b; }
  if (x > 3.4e38f || x < -3.4e38f) { snprintf(b, 16, x > 0.f ? "inf" : "-inf"); return b; }
  const bool neg = x < 0.f; const float a = neg ? -x : x;
  if (a >= 1.0e6f) { snprintf(b, 16, "%s%de6", neg ? "-" : "", (int)(a * 1e-6f)); return b; }
  int ip = (int)a; int fp = (int)((a - (float)ip) * 1000.f + 0.5f);
  if (fp >= 1000) { ip++; fp -= 1000; }
  snprintf(b, 16, "%s%d.%03d", neg ? "-" : "", ip, fp);
  return b;
}
[[maybe_unused]] static constexpr int kSprawlDiagLines = 19;

// Non-blocking line output for the vestige gate log. libDaisy's Logger is only
// non-blocking until two lines have gone out: after that it switches itself to
// blocking mode and waits in `while (!Transmit())` until the computer reads.
// With the capture stopped nothing reads, the main loop hangs there, and the
// controls freeze while audio keeps running (found on hardware, 2026-09-29).
// This formats into its own buffer and calls the USB transmit ONCE: if the port
// is busy or nobody is reading, the line is dropped and counted — never waited.
// Now lives in src/core/io/diag_link.h (shared by all pedals); DiagLine kept
// as the local name.
#define DiagLine diag_link::PrintLine

// ---------------------------------------------------------------------------
// Hardware + control surface + modules
// ---------------------------------------------------------------------------
Hothouse       hw;
PresetLayer    cs;           // what the modules see: the active mode's current sound
Led            led1, led2;   // Hothouse LED_1 / LED_2 (single-colour)

Vestige  vestige;
Mnemonic mnemonic;
Sprawl   sprawl;
Module*  modules[CT3_MODE_COUNT] = { &vestige, &mnemonic, &sprawl };

// The two preset copies in QSPI flash. Main loop only: an erase takes tens of
// ms up to a few hundred; audio keeps running (interrupt, code in SRAM).
struct QspiPort {
  void Read(uint32_t offset, void* dst, size_t size) {
    void* p = hw.seed.qspi.GetData(offset);
    // As PersistentStorage.h: outside internal flash the mapped QSPI is cached,
    // so drop what the cache still holds from before the last write.
    if (System::GetProgramMemoryRegion() != System::MemoryRegion::INTERNAL_FLASH)
      dsy_dma_invalidate_cache_for_buffer((uint8_t*)p, size);
    memcpy(dst, p, size);
  }
  void Write(uint32_t offset, void* src, size_t size) {
    hw.seed.qspi.Erase(offset, offset + size);
    hw.seed.qspi.Write(offset, size, (uint8_t*)src);
  }
};
static QspiPort              qspi_port;
static PresetStore<QspiPort> store(qspi_port);

// Active mode index. Written in the main loop (SW3), read in the audio ISR.
volatile int g_active = CT3_MODE_VESTIGE;

static float wet_buf[CT3_BLOCK_SIZE];
static float pre_buf[CT3_BLOCK_SIZE];   // input after the module's pre-effect (dry + send)
static float mix_smoothed = 0.f;   // smoothed K6 target (0 = dry, 1 = wet)
static float dry_bypass = 0.f;     // smoothed bypass dry-lift (0 = K6 mix, 1 = clean untouched)

// ---------------------------------------------------------------------------
// Audio callback — dispatch to the active module, then K6 dry/wet mix
// ---------------------------------------------------------------------------
// DIAG builds: audio-callback CPU load (peak per heartbeat).
static CpuLoadMeter g_cpu;
void AudioCallback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out,
                   size_t size) {
  if (CT3_DIAG) g_cpu.OnBlockStart();
  // FPU flush-to-zero in the audio IRQ context: denormals on the M7 hit a slow
  // software path that scales with the number of decaying filters (per-grain
  // biquads etc.) — flushing them removes that penalty. Setting it in main()
  // alone does not reliably apply here.
  __set_FPSCR(__get_FPSCR() | (1UL << 24));
  hw.ProcessAllControls();

  // Pre-effect ("a pedal in front"): processes the input for BOTH the module
  // and the dry path below. Default modules leave it untouched.
  for (size_t i = 0; i < size; i++) pre_buf[i] = in[0][i];
  modules[g_active]->PreProcess(pre_buf, size);
  modules[g_active]->Process(pre_buf, wet_buf, size);

  // Modules that own their output (e.g. vestige: looper volume + dry routing on
  // K6/SW2) have already produced the final signal — pass it straight through.
  if (modules[g_active]->OwnsOutput()) {
    for (size_t i = 0; i < size; i++) out[0][i] = out[1][i] = wet_buf[i];
    if (CT3_DIAG) g_cpu.OnBlockEnd();
    return;
  }

  // K6 = mix. Equal-power crossfade, one-pole smoothed to kill zipper noise.
  const float mix_target = MixCurve(RemapKnob(cs.Knob(5)));  // K6 → index 5
  const float byp_target = modules[g_active]->Bypassed() ? 1.f : 0.f;
  for (size_t i = 0; i < size; i++) {
    mix_smoothed += (mix_target - mix_smoothed) * CT3_MIX_SMOOTH;
    dry_bypass    += (byp_target - dry_bypass)  * CT3_MIX_SMOOTH;
    const float wg = sqrtf(mix_smoothed);
    float dg = sqrtf(1.f - mix_smoothed);
    dg += (1.f - dg) * dry_bypass;                 // ramp dry -> unity in bypass
    out[0][i] = out[1][i] = pre_buf[i] * dg + wet_buf[i] * wg;
  }
  if (CT3_DIAG) g_cpu.OnBlockEnd();
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
int main() {
  // CPU clock: 480 MHz (libDaisy's "boost") on silicon revision V, which has
  // the VOS0 core voltage it needs; any other revision (the early rev Y) stays
  // at the 400 MHz default. Checked at boot, so an unexpected chip can never
  // fail to start — the pedal is sealed and the DFU gesture is the only way in.
  // (+20 % CPU; the SDRAM and audio clocks do not change: bit-identical audio.)
  const uint32_t revid = HAL_GetREVID();
  const bool boost = CT3_CPU_BOOST && (revid == REV_ID_V);
  hw.Init(boost);
  hw.seed.StartLog(false);   // non-blocking USB serial log, available for module debugging
  DIAG_LINK_INIT();          // DIAG builds: answer `?` with the BUILD line
  // Enable FPU flush-to-zero: denormals on the Cortex-M7 hit a slow software path
  // that spikes the audio callback (starving the UI/main loop) once many filters
  // decay toward zero — e.g. the per-grain band biquads in the multiband freeze.
  // Flushing denormals to zero removes that penalty. Helps every filter/DSP block.
  __set_FPSCR(__get_FPSCR() | (1UL << 24));   // FPSCR.FZ = 1
  hw.SetAudioBlockSize(CT3_BLOCK_SIZE);
  hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);
  const float sr = hw.AudioSampleRate();
  if (CT3_DIAG) g_cpu.Init(sr, CT3_BLOCK_SIZE);
  if (CT3_DIAG) vestige.SetDiagClock([]() -> uint32_t { return System::GetUs(); });

  cs.Init(hw);
  led1.Init(hw.seed.GetPin(Hothouse::LED_1), false);
  led2.Init(hw.seed.GetPin(Hothouse::LED_2), false);

  for (int i = 0; i < CT3_MODE_COUNT; i++) modules[i]->Init(sr);

  // Stored sounds: every mode that has been used gets its tempo etc. back.
  {
    Ct3Image img;
    if (store.Load(img)) cs.SetImage(img);
    for (int i = 0; i < CT3_MODE_COUNT; i++) {
      const Ct3Sound& s = cs.Image().cur[i];
      if (s.valid) modules[i]->RestoreExtras(s.x, s.knobs);
    }
  }

  // SW3 (toggle index 2): 0=UP=vestige, 1=MIDDLE=mnemonic, 2=DOWN=sprawl.
  int sel = cs.Switch(2);
  if (sel < 0 || sel >= CT3_MODE_COUNT) sel = 0;
  g_active = sel;
  modules[g_active]->Activate();

  hw.StartAdc();
  hw.StartAudio(AudioCallback);

  while (true) {
    hw.DelayMs(10);
    cs.Tick(10);
    if (!cs.Ready()) continue;   // the first ticks: ADC and switch debounce settle

    // SW3 mode selection (shell-owned, uniform across the bundle). Mode(), not
    // Switch(2): the module must run with the sound the layer selected this tick.
    const int next = cs.Mode();
    if (next != g_active) {
      modules[g_active]->Deactivate();
      g_active = next;
      modules[g_active]->Activate();
    }

    if (cs.TakeRestore()) modules[g_active]->RestoreExtras(cs.Sound().x, cs.Sound().knobs);   // preset loaded

    // Active module's control-rate hook (its footswitches, knobs, LEDs).
    modules[g_active]->Controls(cs, led1, led2);
    cs.AfterControls(modules[g_active]->ReadExtras());
    cs.DrawLeds(led1, led2);     // preset mode / confirmation over the module's LEDs
    led1.Update();
    led2.Update();
    if (cs.TakeWrite()) store.Write(cs.Image());

    DIAG_LINK_POLL(hw.seed, "chronotron3");   // DIAG builds: BUILD line on `?`

    // Sprawl diagnostics: a fault picture (taken in the ISR at the offending
    // sample) has priority; otherwise a heartbeat every 2 s. One line per tick.
    if (CT3_DIAG && g_active == CT3_MODE_SPRAWL) {
      static SprawlDebug snap;
      static int  line = -1;                 // -1 = idle
      static uint32_t last_hb = 0;
      static int  silent_hbs = 0;
      static bool banner = false;
      const uint32_t now = System::GetNow();
      if (line < 0) {
        if (sprawl.DebugTakeFaultSnapshot(snap)) { line = 0; }
        else if (now - last_hb >= 2000) {
          sprawl.DebugFillLive(snap); last_hb = now; line = 0;
          // "wet silent while input present and feedback engaged" — the second
          // class of event reported by ear, which is NOT a non-finite fault.
          const bool silent = (snap.in_pk > 0.02f && snap.wet_pk < 0.0005f && snap.fb_amt > 0.05f);
          silent_hbs = silent ? silent_hbs + 1 : 0;
          if (silent_hbs >= 2) snap.stage = -1;     // marks the HB line
        }
      }
      if (line >= 0) {
        const SprawlDebug& d = snap;
        switch (line) {
        case 0:
          if (!banner) { diag_link::PrintLine("SP DIAG online (DIAG=1 build)"); banner = true; }
          diag_link::PrintLine("SP %s t=%u n=%u",
              d.stage == -1 ? "HB *** WET SILENT ***" : d.stage == 1 ? "FAULT @grain-sum" :
              d.stage == 2 ? "FAULT @wet-bus" : d.stage == 3 ? "FAULT @post-reverb" : "HB",
              (unsigned)d.t_ms, (unsigned)d.fault_count);
          break;
        case 1: diag_link::PrintLine("ctl k=%s %s %s %s %s sw=%d%d tap=%s", F3(d.k1), F3(d.k2), F3(d.k3), F3(d.k4), F3(d.k5), d.sw1, d.sw2, F3(d.tap)); break;
        case 2: diag_link::PrintLine("st  frz=%d byp=%d pan=%s snd=%s", d.frozen, d.bypassed, F3(d.panic), F3(d.send)); break;
        case 3: diag_link::PrintLine("prm fb=%s rv=%s k2s=%s k3m=%s gl=%s cl=%d lv=%d tex=%d hm=%d", F3(d.fb_amt), F3(d.rev_amt), F3(d.k2_scale), F3(d.k3mag), F3(d.glitch), d.cloud, d.live, d.tex, d.harmony); break;
        case 4: diag_link::PrintLine("rng maxr=%u base=%u glen=%u bint=%u wpos=%u", (unsigned)d.max_range, (unsigned)d.base_delay, (unsigned)d.grain_len, (unsigned)d.base_interval, (unsigned)d.wpos); break;
        case 5: diag_link::PrintLine("grn act=%d tmr=%d nxt=%d hold=%d ratio=%s bad=%02x", d.active_voices, d.grain_timer, d.next_voice, d.hold_ctr, F3(d.cached_ratio), d.bad_voice_mask); break;
        case 6: case 7: case 8: case 9: {
          const int a = (line - 6) * 2, b = a + 1;
          diag_link::PrintLine("v%d a%d d%u l%u r%d n%d p%s o=%s | v%d a%d d%u l%u r%d n%d p%s o=%s",
              a, d.v[a].active, (unsigned)d.v[a].delay, (unsigned)d.v[a].len, d.v[a].rev, d.v[a].loops, F3(d.v[a].rate), F3(d.v[a].last_out),
              b, d.v[b].active, (unsigned)d.v[b].delay, (unsigned)d.v[b].len, d.v[b].rev, d.v[b].loops, F3(d.v[b].rate), F3(d.v[b].last_out));
          break; }
        case 10: diag_link::PrintLine("fbk duck=%s onp=%s hp=%s,%s", F3(d.duck_env), F3(d.onplay_env), F3(d.hp0), F3(d.hp1)); break;
        case 11: diag_link::PrintLine("env pw=%s env=%s slow=%s", F3(d.prev_wet), F3(d.grain_env), F3(d.trans_slow)); break;
        case 12: diag_link::PrintLine("deg ch=%d/%d mix=%s d=%s/%s warb=%s ng=%s sg=%s", d.deg.chain, d.deg.tgt_chain, F3(d.deg.mix), F3(d.deg.d), F3(d.deg.d_tgt), F3(d.warble_int), F3(d.deg.noise_gate), F3(d.deg.noise_sgate)); break;
        case 13: diag_link::PrintLine("deg nz=%s env=%s fclk=%s fold=%s/%s", F3(d.deg.nz_det), F3(d.deg.env), F3(d.deg.f_clk), F3(d.deg.fold_blend), F3(d.deg.fold_drive)); break;
        case 14: diag_link::PrintLine("bbd hl=%d hold=%s inz=%s,%s recz=%s,%s", d.deg.hold_len, F3(d.deg.bbd_hold), F3(d.deg.in_z1), F3(d.deg.in_z2), F3(d.deg.rec_z1), F3(d.deg.rec_z2)); break;
        case 15: diag_link::PrintLine("bbd lossz=%s dc=%s,%s", F3(d.deg.loss_z), F3(d.deg.dc_x1), F3(d.deg.dc_y1)); break;
        case 16: diag_link::PrintLine("tap sx1=%s lpz=%s hp=%s,%s hb=%s,%s", F3(d.deg.sat_x1), F3(d.deg.tape_lp_z), F3(d.deg.hp_x1), F3(d.deg.hp_y1), F3(d.deg.hb_z1), F3(d.deg.hb_z2)); break;
        case 17: diag_link::PrintLine("tap drop=%s snag=%s", F3(d.deg.drop_g), F3(d.deg.snag)); break;
        case 18: diag_link::PrintLine("met in=%s grn=%s tex=%s wet=%s dec=%s rml=%s", F3(d.in_pk), F3(d.grain_pk), F3(d.tex_pk), F3(d.wet_pk), F3(d.decim_hold), F3(d.ringmod_lp)); break;
        }
        if (++line >= kSprawlDiagLines) line = -1;
      }
    }

    // Vestige capture-gate log (DIAG builds only). One record per 10 ms tick —
    // the logger drops bursts — plus a heartbeat every 2 s. Levels are printed
    // x100000 as integers (1 = 0.00001), since %f does not exist here and F3's
    // three decimals would flatten the quiet end of the meter to 0.000.
    //   M t f= g= base= R|- b0|1   meter trace every 20 ms (fast, gate, onset baseline, recording, re-arm block)
    //   O t f= base= r= g= ...     onset detected (r = fast / baseline)
    //   S t why=L|O side= ...      capture start (L = level gate, O = onset)
    //   E t why=S|C|c|R raw= Q=    capture end (S silence, C ceiling, c ceiling after the sound ended, R request)
    //   B t lift=Q|O               re-arm block lifted (Q = went quiet, O = onset)
    //   VS RHY CCW#n t k3= u= ks= kr= kd= |bars|
    //                              K3 mode-1 rhythm #n now playing, numbered per K3 side
    //                              (CCW#n traditional table / CW#n academic table; debounced
    //                              ~250 ms; engine 1: #row+1, row= kd= drot= slot=; engine 2:
    //                              CCW#n or CW#n = row+1 t= k3= u= S=.. | R=.. | D=.. |bars|;
    //                              "off" when it stops)
    //   VS RHY LIST ...            once at start: header (engine 2: ccw= cw= row counts), then
    //                              one line per number, one per main-loop iteration:
    //                              CCW#n ks= kr= kd= u=from..to k3=from..to |bars|
    //                              (engine 2: CCW#1.. then CW#1.., each S=<A> k/n r |
    //                              R=<duck|neg> <B> k/n r | D=overlaps k3=from..to |bars| — the
    //                              exact values of both voices; the decimates = where they
    //                              overlap, D in the bars)
    if (CT3_DIAG && g_active == CT3_MODE_VESTIGE) {
      static uint32_t vs_hb = 0;
      static bool vs_banner = false;
      const uint32_t now = System::GetNow();
      auto L = [](float x) -> unsigned {
        return (x > 0.f && x < 40000.f) ? (unsigned)(x * 100000.f + 0.5f) : 0u;
      };
      if (!vs_banner) {
        DiagLine("VS DIAG online (DIAG=1 build), levels x100000, chip rev 0x%x, core %u MHz",
                 (unsigned)HAL_GetREVID(), (unsigned)(SystemCoreClock / 1000000u));
        vs_banner = true; vs_hb = now;
      } else if (now - vs_hb >= 2000) {
        vs_hb = now;
        // cpu = peak audio-callback load since the last heartbeat (x1000, 1000 =
        // the whole block); cap / pool = grains refused at the grain cap / with
        // the pool full; jumps = timing read jumps; plans = timing pass plans
        // (all cumulative).
        const unsigned cpu = (unsigned)(g_cpu.GetMaxCpuLoad() * 1000.f + 0.5f);
        g_cpu.Reset();
        // (One line: a second DiagLine right after is dropped — USB still busy.)
        // plan / tick / proc = longest pass plan / block change step / whole
        // vestige block since the last heartbeat (us; the block budget is
        // 1000); live loops, peak grains, K1 side (-1 / 0 / 1) and mix.
        DiagLine("VS HB t=%u T=%u usb=%u cpu=%u k3=%s cap=%u jumps=%u plan=%u tick=%u proc=%u live=%d gmax=%d k1=%d/%s",
            (unsigned)now, (unsigned)vestige.DiagT(), (unsigned)diag_link::Drops(), cpu, F3(vestige.DiagK3()),
            (unsigned)vestige.DiagCapDrops(), (unsigned)vestige.DiagJumps(), (unsigned)vestige.TakePlanUs(),
            (unsigned)vestige.TakeTickUs(), (unsigned)vestige.TakeProcUs(), vestige.DiagLive(),
            vestige.TakeGrainMax(), vestige.DiagK1(), F3(vestige.DiagSpX()));
      } else if (const char* rl = vestige.DiagRhyLine()) {
        // K3 mode-1 rhythm line (prepared in Controls, debounced): its own tick.
        // Kept pending and re-sent next tick if the port was busy (a few tries).
        static int rhy_tries = 0;
        const uint32_t drops = diag_link::Drops();
        DiagLine("%s", rl);
        if (diag_link::Drops() == drops || ++rhy_tries >= 5) { vestige.DiagRhyDone(); rhy_tries = 0; }
      } else {
        Vestige::GateDiag r;
        if (vestige.DiagPop(r)) {
          const unsigned tms = r.t / 48u;
          switch (r.kind) {
          case 'M': DiagLine("M %u f=%u g=%u base=%u %c b%d", tms, L(r.a), L(r.b), L(r.c), r.why, r.flag); break;
          case 'O': DiagLine("O %u f=%u base=%u r=%s g=%u %c b%d", tms, L(r.a), L(r.b), F3(r.c), L(r.d), r.why, r.flag); break;
          case 'S': DiagLine("S %u why=%c side=%d f=%u g=%u open=%u close=%u T=%u", tms, r.why, r.flag, L(r.a), L(r.b), L(r.c), L(r.d), (unsigned)r.u); break;
          case 'E': DiagLine("E %u why=%c raw=%u Q=%u f=%u g=%u b%d", tms, r.why, (unsigned)r.u, (unsigned)r.w, L(r.a), L(r.b), r.flag); break;
          case 'B': DiagLine("B %u lift=%c f=%u g=%u", tms, r.why, L(r.a), L(r.b)); break;
          default: break;
          }
        }
      }
    }

    // Mnemonic DIAG: one line whenever the PLL zone (K3, SW2 DOWN) changes:
    //   MN PLL t=<ms> zone=<1..N> raw=<K3 raw x1000> k3=<remapped x1000>
    if (CT3_DIAG && g_active == CT3_MODE_MNEMONIC) {
      static int mn_zone = -2;
      const int z = mnemonic.DiagPllZone();
      if (z != mn_zone) {
        mn_zone = z;
        if (z >= 0)
          DiagLine("MN PLL t=%u zone=%d raw=%u k3=%u", (unsigned)System::GetNow(), z + 1,
                   (unsigned)(cs.Knob(2) * 1000.f + 0.5f), (unsigned)(RemapKnob(cs.Knob(2)) * 1000.f + 0.5f));
      }
    }

    // Reserved gesture: both footswitches held → Daisy bootloader (DFU).
    // The pedal is sealed; this is the only entry path. Not in preset mode.
    if (cs.BootloaderHold()) {
      hw.StopAdc();
      hw.StopAudio();
      for (int i = 0; i < 8; i++) {
        led1.Set(1.f); led2.Set(0.f); led1.Update(); led2.Update();
        System::Delay(75);
        led1.Set(0.f); led2.Set(1.f); led1.Update(); led2.Update();
        System::Delay(75);
      }
      System::ResetToBootloader(System::BootloaderMode::DAISY_INFINITE_TIMEOUT);
    }
  }
  return 0;
}
