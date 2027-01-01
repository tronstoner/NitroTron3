// test_unified_harness.cpp — the unified pedal's COMPLETE firmware (its own
// main()) on stubbed hardware: virtual knobs, toggles, footswitches and flash.
//
// Every Boot() is one power-on in its own process (fork), so all state starts
// fresh; only the flash (shared memory) survives, as on the pedal. A boot's
// script runs from hw.DelayMs(), i.e. in the pedal's own loop order.
// Not covered: real flash timing, USB, CPU load.

#include <functional>
#include <random>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

#define main pedal_main
#include "../../pedals/unified/main.cpp"
#undef main

uint32_t daisy::System::now_ms = 0;
daisy::AudioHandle::AudioCallback g_host_cb = nullptr;
static uint8_t* flash;
static int fails = 0;

// ---- in a boot ----------------------------------------------------------------
static int  g_bad = 0;
static float g_level = 0.1f, g_out_rms = 0.f, g_max_diff = 0.f;   // input level; last Run(): wet+dry level, |out - in|
#define OK(c) do { if (!(c)) { g_bad++; printf("    line %d: %s\n", __LINE__, #c); } } while (0)

static float Strings() {
  static std::mt19937 r{5}; static std::vector<float> b; static size_t p = 0; static float lp = 0.f; static long n = 0;
  static const float hz[] = {55.f, 73.4f, 98.f, 110.f};
  if (n % 24000 == 0) { b.assign((size_t)(48000.f / hz[(n / 24000) % 4]), 0.f); std::uniform_real_distribution<float> u(-1, 1); for (float& x : b) x = u(r); p = 0; }
  const bool rest = (n % 96000) > 72000; n++;
  lp += .5f * (b[p] - lp); b[p] = lp * .996f; const float y = b[p]; p = (p + 1) % b.size();
  return rest ? 0.f : y * g_level;
}
// ms of pedal time. Called only from a script, which itself runs inside DelayMs.
static void Audio(size_t ms) {
  for (size_t k = 0; k < ms; k++) {
    float in[48], l[48], r[48]; for (float& x : in) x = Strings();
    const float* ip[2] = {in, in}; float* op[2] = {l, r};
    if (g_host_cb) {
      g_host_cb(ip, op, 48);
      for (int i = 0; i < 48; i++) { if (!std::isfinite(l[i]) || fabsf(l[i]) > 20.f) { printf("    bad sample\n"); _exit(1); }
        g_out_rms += l[i] * l[i]; g_max_diff = fmaxf(g_max_diff, fabsf(l[i] - in[i])); }
    }
    daisy::System::now_ms++;
  }
}
// The script and the pedal's main() are two coroutines (threads would do; ucontext is deprecated on macOS):
// the script is a list of steps, each a wait (ms) and an action.
struct Step { uint32_t wait; std::function<void()> f; };
static std::vector<Step> g_steps; static size_t g_at = 0; static uint32_t g_due = 0;
static void Do(uint32_t wait, std::function<void()> f) { g_steps.push_back({wait, f}); }
void HostDelayMs(size_t ms) {
  Audio(ms);
  while (g_at < g_steps.size() && daisy::System::now_ms - g_due >= g_steps[g_at].wait) {
    g_due = daisy::System::now_ms;
    g_steps[g_at++].f();
    g_out_rms = g_max_diff = 0.f;
  }
  if (g_at == g_steps.size()) { fflush(stdout); _exit(g_bad ? 1 : 0); }
}
static void Foot(int f, bool d) { hw.switches[clevelandmusicco::Hothouse::FOOTSWITCH_1 + f].down = d; }
static void Press(int f, uint32_t before, uint32_t held) { Do(before, [=] { Foot(f, true); }); Do(held, [=] { Foot(f, false); }); }
static void Both() { Do(200, [] { Foot(0, true); Foot(1, true); }); Do(100, [] { Foot(0, false); Foot(1, false); }); }
static void Knobs(float v) { for (float& k : hw.knob) k = v; }
static HarnessCore& C() { return cs.core; }
static const char* Mod(int s) { return slots.info[s]->name; }

// ---- power-on ---------------------------------------------------------------------
static int Boot(const char* what, std::function<void()> script, long cut = -1, int expect = 0) {
  fflush(stdout);
  const pid_t pid = fork();
  if (pid == 0) { daisy::QSPIHandle::mem = flash; daisy::QSPIHandle::cut = cut; daisy::System::now_ms = 500; g_due = 500; script(); pedal_main(); _exit(2); }
  int st = 0; waitpid(pid, &st, 0);
  const int rc = WIFEXITED(st) ? WEXITSTATUS(st) : 100 + WTERMSIG(st);
  if (what) { printf("%s  %s%s\n", rc == expect ? "ok  " : "FAIL", what, rc == expect ? "" : (" (exit " + std::to_string(rc) + ")").c_str()); fails += rc != expect; }
  return rc;
}
static void Blank() { memset(flash, 0xFF, 0x40000); }

int main() {
  flash = (uint8_t*)mmap(nullptr, 0x40000, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
  Blank();
  Boot("new pedal: Bordun / Sprawl / Schism, bass, plays the physical knobs", [] {
    Knobs(.4f); hw.knob[5] = .9f;
    Do(300, [] { OK(!strcmp(Mod(0), "bordun") && !strcmp(Mod(1), "sprawl") && !strcmp(Mod(2), "schism")); OK(slots.info[0] == &kBordunBassInfo);
                 OK(C().Live(0) && cs.Knob(0) == .4f); hw.knob[0] = .7f; });
    Do(100, [] { OK(cs.Knob(0) == .7f); });
    Do(2000, [] { OK(g_out_rms > 1e-3f); });
    Do(4000, [] {});
  });
  Boot("next start: the stored sound plays until a knob is moved", [] {
    Knobs(.1f);
    Do(200, [] { OK(cs.Knob(0) == .7f && !C().Live(0)); hw.knob[0] = .11f; });
    Do(50, [] { OK(cs.Knob(0) == .7f); hw.knob[0] = .3f; });
    Do(50, [] { OK(cs.Knob(0) == .3f && cs.Knob(1) == .4f); });
  });
  Boot("footswitches: save to preset 1 while held, load, back to zero", [] {
    Knobs(.1f);
    Both(); Do(50, [] { OK(C().Open()); Foot(0, true); });
    Do(1400, [] { OK(C().Open()); });
    Do(200, [] { OK(!C().Open() && C().Loaded() == 1); });
    Do(300, [] { Foot(0, false); });
    Do(200, [] { OK(!g_bypass); hw.knob[0] = .9f; });          // change on the preset: temporary
    Do(50, [] { OK(cs.Knob(0) == .9f && C().GetImage().bank[MOD_BORDUN][0].cur.knobs[0] == .7f); });
    Both(); Press(0, 50, 100); Do(50, [] { OK(cs.Knob(0) == .7f && C().Loaded() == 1); });
    Both(); Both(); Do(50, [] { OK(C().Loaded() == 0); hw.knob[1] = .8f; });
    Do(4000, [] { OK(cs.Knob(1) == .8f); });
  });
  Boot("starts on zero, preset 1 is there", [] {
    Do(200, [] { OK(C().Loaded() == 0 && cs.Knob(1) == .8f); const SoundBank& b = C().GetImage().bank[MOD_BORDUN][0]; OK(b.preset[0].valid && b.preset[0].knobs[1] == .4f && !b.preset[1].valid && b.preset[0].rev == 1); });
  });
  Boot("FS2 bypass on Bordun and Schism: output = input, sample for sample", [] {
    Knobs(.5f); hw.knob[5] = 1.f;
    Do(1000, [] { OK(g_max_diff > 1e-3f); });
    Press(1, 0, 60); Do(200, [] { OK(g_bypass); }); Do(1000, [] { OK(g_max_diff == 0.f); hw.tsw[2] = 2; });
    Do(100, [] { OK(C().Slot() == 2); }); Do(1000, [] { OK(g_max_diff == 0.f); });
  });
  Boot("live input: heard at once, kept, a moved knob takes over again", [] {
    Knobs(.5f);
    Do(200, [] { hw.knob[2] = .6f; });
    Do(50, [] { OK(C().Live(2)); C().RemoteKnob(2, .25f); OK(cs.Knob(2) == .25f); });
    Do(300, [] { OK(cs.Knob(2) == .25f); hw.knob[2] = .61f; });          // ADC noise is no move
    Do(50, [] { OK(cs.Knob(2) == .25f); hw.knob[2] = .7f; });
    Do(50, [] { OK(cs.Knob(2) == .7f); C().RemoteSwitch(0, 2); OK(cs.Switch(0) == 2); C().RemoteKnob(2, 7.f); C().RemoteKnob(9, .5f); C().RemoteKnob(2, NAN); OK(cs.Knob(2) == .7f); });
    Do(50, [] { hw.tsw[0] = 1; }); Do(50, [] { OK(cs.Switch(0) == 1); C().RemoteSlot(1); });
    Do(50, [] { OK(C().Slot() == 1 && g_active == 1); hw.tsw[2] = 2; }); Do(50, [] { OK(g_active == 2); });
    Do(10, [] { C().RemoteSlot(0); }); Do(50, [] { C().RemoteKnob(3, .33f); C().RemoteSave(2); });
    Do(50, [] { OK(C().Loaded() == 2); OK(C().RemoteLoad(1) && C().RemoteLoad(0)); });
    Do(50, [] { OK(C().Loaded() == 0 && cs.Knob(3) == .33f); });
    Do(5000, [] {});
  });
  Boot("... and is stored", [] { Do(200, [] { OK(cs.Knob(2) == .7f && cs.Knob(3) == .33f && C().GetImage().bank[MOD_BORDUN][0].preset[1].knobs[3] == .33f); }); });
  Boot("new modules wait: nothing restarts, the old ones play on", [] {
    Do(200, [] { const uint8_t m[3] = {MOD_VESTIGE, MOD_SPRAWL, MOD_SPRAWL}; OK(!C().RestartPending()); OK(C().RemoteSetup(m, INST_GUITAR)); OK(C().RestartPending());
                 const uint8_t bad[3] = {0, 1, 77}; OK(!C().RemoteSetup(bad, 0)); OK(!C().RemoteSetup(m, 5)); });
    Do(8000, [] { OK(!strcmp(Mod(0), "bordun") && slots.info[0] == &kBordunBassInfo && C().RestartPending() && g_out_rms > 1e-3f); });
  });
  Boot("after the player's restart they run; two Sprawls: one engine, own sounds and tempo", [] {
    Knobs(.5f); hw.tsw[2] = 1;
    Do(300, [] { OK(!C().RestartPending() && !strcmp(Mod(0), "vestige") && slots.mod[1] == slots.mod[2]); OK(C().Slot() == 1); C().RemoteKnob(3, .2f); });
    Press(0, 100, 50); Press(0, 450, 50);                       // tap 500 ms
    Do(200, [] { OK(fabsf(C().Playing().x.tempo - 24000.f) < 500.f); hw.tsw[2] = 2; });
    Do(100, [] { OK(C().Slot() == 2 && C().Playing().x.tempo == 0.f && slots.mod[2]->ReadExtras().tempo == 0.f); OK(cs.Knob(3) == .5f); C().RemoteKnob(3, .9f); hw.tsw[2] = 1; });
    Do(100, [] { OK(cs.Knob(3) == .2f && fabsf(slots.mod[1]->ReadExtras().tempo - 24000.f) < 500.f); });
    Do(1500, [] { const uint8_t m[3] = {MOD_BORDUN, MOD_SPRAWL, MOD_SCHISM}; OK(C().RemoteSetup(m, INST_GUITAR)); });
    Do(4000, [] {});
  });
  Boot("back again: Bordun has its presets, now on guitar", [] {
    Do(200, [] { OK(slots.info[0] == &kBordunGuitarInfo && slots.info[2] == &kSchismGuitarInfo); OK(cs.Knob(3) == .33f && C().GetImage().bank[MOD_BORDUN][0].preset[0].valid);
                 OK(C().GetImage().bank[MOD_SPRAWL][1].cur.knobs[3] == .9f); });
  });
  Boot("the DFU gesture still works", [] { Do(200, [] { Foot(0, true); Foot(1, true); }); Do(5000, [] {}); }, -1, 3);

  // ---- one bypass state for the whole pedal ----
  // Every pair of modules, both directions, off and on. Six choices of three
  // hold all 15 pairs; each is walked 0-1-2-0-2-1-0.
  static const uint8_t kTrios[][3] = {
      {MOD_BORDUN, MOD_SPRAWL, MOD_SCHISM}, {MOD_BORDUN, MOD_SPRAWL, MOD_ARMITAGE},
      {MOD_SCHISM, MOD_ARMITAGE, MOD_MNEMONIC}, {MOD_SCHISM, MOD_ARMITAGE, MOD_VESTIGE},
      {MOD_MNEMONIC, MOD_VESTIGE, MOD_BORDUN}, {MOD_MNEMONIC, MOD_VESTIGE, MOD_SPRAWL},
      // two slots, one engine
      {MOD_SPRAWL, MOD_SPRAWL, MOD_BORDUN}, {MOD_VESTIGE, MOD_BORDUN, MOD_VESTIGE}, {MOD_MNEMONIC, MOD_SCHISM, MOD_MNEMONIC}};
  // Right after a switch: the module's state, the shell's, LED 2, and the signal.
  static auto state = [](int s, bool off) {
    const bool own = slots.info[s]->own_bypass;
    const bool good = g_active == s && (own ? !g_bypass && slots.mod[s]->Bypassed() == off : g_bypass == off) &&
                      led2.v_ == (off ? 0.f : 1.f) && (own || !off || g_max_diff == 0.f);
    if (!good) { g_bad++; printf("    %s (slot %d) should be %s: g_active %d g_bypass %d led2 %g diff %g\n", Mod(s), s, off ? "off" : "on", g_active, (int)g_bypass, led2.v_, g_max_diff); }
  };
  for (const auto& t : kTrios) {
    Blank();
    Boot(nullptr, [&t] { Do(200, [&t] { OK(C().RemoteSetup(t, 0)); }); Do(200, [] {}); });
    const std::string name = std::string("bypass stays across ") + kModules[t[0]][0]->name + " / " + kModules[t[1]][0]->name + " / " + kModules[t[2]][0]->name;
    Boot(name.c_str(), [] {
      Knobs(.5f); hw.knob[5] = 1.f; g_level = 0.f;               // silent while on: a recording Vestige flickers LED 2
      Do(200, [] { state(0, false); });
      for (int off = 0; off < 2; off++) {
        if (off) { Press(1, 50, 60); Do(200, [] { g_level = .1f; }); }
        for (int to : {1, 2, 0, 2, 1, 0}) {                      // by SW3
          Do(300, [to] { hw.tsw[2] = to; });
          Do(10, [to, off] { state(to, off); });
        }
        for (int to : {1, 2, 0, 2, 1, 0}) {                      // by the editor
          Do(300, [to] { C().RemoteSlot(to); });
          Do(10, [to, off] { state(to, off); });
        }
        Do(300, [off] { state(0, off); });
      }
      // switched on again in each module: on in the others too
      for (int s = 0; s < 3; s++) {
        Do(100, [s] { g_level = 0.f; hw.tsw[2] = s; });
        Press(1, 100, 60);
        Do(200, [s] { state(s, s % 2 == 1); });                  // off -> on, on -> off, off -> on
        Do(10, [s] { hw.tsw[2] = (s + 1) % 3; });
        Do(10, [s] { state((s + 1) % 3, s % 2 == 1); });
        Do(10, [] {});
      }
    });
  }
  Blank();
  Boot(nullptr, [] { Do(200, [] { const uint8_t m[3] = {MOD_BORDUN, MOD_SPRAWL, MOD_MNEMONIC}; OK(C().RemoteSetup(m, 0)); }); Do(200, [] {}); });
  Boot("bypassed on Bordun into a fresh Sprawl / Mnemonic: the dry stays at unity", [] {
    Knobs(.5f); hw.knob[5] = 1.f;
    Press(1, 200, 60); Do(500, [] { OK(g_bypass && g_max_diff == 0.f); hw.tsw[2] = 1; });
    Do(10, [] { OK(g_max_diff < 1e-3f); });
    Do(500, [] { OK(g_max_diff < 1e-3f); hw.tsw[2] = 2; });
    Do(10, [] { OK(g_max_diff < 1e-3f); });
  });
  Boot("FS2 held (clear all) in Sprawl / Mnemonic: off everywhere", [] {
    Knobs(.5f); hw.knob[5] = 1.f;
    for (int s = 1; s < 3; s++) {
      Do(200, [s] { hw.tsw[2] = s; });
      Press(1, 100, 1200);
      Do(200, [s] { state(s, true); hw.tsw[2] = 0; });
      Do(10, [] { state(0, true); });
      Press(1, 100, 60); Do(200, [s] { state(0, false); hw.tsw[2] = s; });
      Do(10, [s] { state(s, false); });
    }
  });
  Blank();
  Boot(nullptr, [] { Do(200, [] { const uint8_t m[3] = {MOD_BORDUN, MOD_VESTIGE, MOD_SCHISM}; OK(C().RemoteSetup(m, 0)); }); Do(200, [] {}); });
  Boot("Vestige entered bypassed: off, its loop is deleted; held: kept", [] {
    Knobs(.5f); hw.knob[1] = .8f; hw.knob[5] = 1.f;
    Do(100, [] { hw.tsw[2] = 1; });
    Do(9000, [] { OK(g_out_rms > 1e-2f); hw.tsw[2] = 0; });                 // it loops
    Press(1, 100, 60); Do(200, [] { state(0, true); hw.tsw[2] = 1; g_level = 0.f; });
    Do(10, [] { state(1, true); });
    Do(12000, [] {}); Do(1000, [] { OK(g_out_rms < 1e-4f); });
    Press(1, 10, 60); Do(100, [] { g_level = 0.f; }); Do(6000, [] { state(1, false); OK(g_out_rms < 1e-4f); g_level = .1f; });
    Do(9000, [] { OK(g_out_rms > 1e-2f); });
    Press(1, 10, 1200); Do(200, [] { hw.tsw[2] = 0; g_level = 0.f; });       // hold: keep the loops
    Press(1, 100, 60); Do(200, [] { state(0, true); hw.tsw[2] = 1; });
    Do(12000, [] { OK(slots.mod[1]->Bypassed()); });
    Press(1, 10, 60); Do(3000, [] {}); Do(3000, [] { OK(!slots.mod[1]->Bypassed() && g_out_rms > 1e-2f); });
  });

  // Sensitivity: Vestige on soft playing.
  for (int db : {0, 12}) {
    Blank();
    Boot(db ? "sensitivity +12 dB: Vestige records soft playing" : "sensitivity 0 dB: Vestige ignores it, as today", [db] {
      Do(200, [] { const uint8_t m[3] = {MOD_VESTIGE, MOD_SPRAWL, MOD_SCHISM}; C().RemoteSetup(m, 0); }); Do(200, [] {}); });
    Boot(db ? "  ... +12 dB" : "  ... 0 dB", [db] {
      g_level = .02f; Knobs(.5f); hw.knob[1] = .8f; hw.knob[5] = 1.f;
      Do(200, [db] { OK(C().Detect(MOD_VESTIGE) == 1.f); C().RemoteSens(MOD_VESTIGE, db); C().RemoteSens(MOD_VESTIGE, 40); });
      Do(50, [] { OK(!slots.mod[0]->Bypassed()); });                // the pedal starts on, Vestige too
      Do(6000, [] {});
      Do(3000, [db] { const bool heard = g_out_rms > 1e-2f; OK(heard == (db > 0)); });   // fully wet: a loop is ~1, the dry residue ~1e-5
      Do(3500, [] {}); });
    if (db) Boot("  ... is stored", [] { Do(200, [] { OK(C().GetImage().setup.sens[MOD_VESTIGE] == 12 && fabsf(C().Detect(MOD_VESTIGE) - .2512f) < 1e-3f && C().Detect(MOD_SPRAWL) == 1.f); }); });
  }

  // ChronoTron3's sounds.
  Blank();
  {
    struct P { void Read(uint32_t o, void* d, size_t n) { memcpy(d, flash + o, n); } void Write(uint32_t o, void* s, size_t n) { memcpy(flash + o, s, n); } } port;
    ct3::PresetStore<P> st(port); ct3::Ct3Image im;
    im.cur[ct3::CT3_MODE_VESTIGE].valid = 1; im.cur[ct3::CT3_MODE_VESTIGE].knobs[1] = .77f;
    im.preset[ct3::CT3_MODE_MNEMONIC][1].valid = 1; im.preset[ct3::CT3_MODE_MNEMONIC][1].knobs[4] = .22f; im.preset[ct3::CT3_MODE_MNEMONIC][1].x.tempo = 432.f;
    im.cur[ct3::CT3_MODE_SPRAWL].valid = 1; im.cur[ct3::CT3_MODE_SPRAWL].sw1 = 2;
    st.Write(im);
  }
  const std::vector<uint8_t> before(flash, flash + 0x30000);
  Boot("first start takes over ChronoTron3's sounds", [] { Do(300, [] { const Image& i = C().GetImage(); OK(i.bank[MOD_VESTIGE][0].cur.knobs[1] == .77f && i.bank[MOD_MNEMONIC][0].preset[1].x.tempo == 432.f && i.bank[MOD_SPRAWL][0].cur.sw1 == 2);
                                                                    OK(!i.bank[MOD_BORDUN][0].cur.valid); }); });
  { const bool same = !memcmp(before.data(), flash, before.size()); printf("%s  ... and leaves the originals alone\n", same ? "ok  " : "FAIL"); fails += !same; }

  Blank();
  Boot("Bordun, Schism, Armitage: FS1 does nothing, LED 1 off, LED 2 = effect on", [] { Do(200, [] { const uint8_t m[3] = {MOD_BORDUN, MOD_SCHISM, MOD_ARMITAGE}; C().RemoteSetup(m, 0); }); Do(200, [] {}); });
  Boot("  ...", [] {
    Knobs(.5f); hw.knob[5] = 1.f; g_level = .3f;
    for (int s = 0; s < 3; s++) {
      Do(200, [s] { hw.tsw[2] = s; });
      Press(0, 300, 60);
      Do(300, [] { OK(!cs.Foot(0).down && !cs.Foot(0).rising && !g_bypass && led1.v_ == 0.f && led2.v_ == 1.f); });
      Do(2000, [] { OK(g_out_rms > 1e-3f); });                    // still sounds
      Press(1, 0, 60); Do(200, [] { OK(g_bypass && led1.v_ == 0.f && led2.v_ == 0.f); });
      Press(1, 0, 60); Do(200, [] { OK(!g_bypass); });
    }
  });

  // ---- which sounds a module gets when modules are changed ----
  Blank();
  Boot("a second Sprawl above the first: the first keeps its sounds", [] {
    hw.tsw[2] = 1;
    Do(200, [] { C().RemoteKnob(0, .21f); C().RemoteSave(1); });
    Do(100, [] { const uint8_t m[3] = {MOD_SPRAWL, MOD_SPRAWL, MOD_SCHISM}; OK(C().RemoteSetup(m, 0)); const Setup& u = C().GetImage().setup; OK(u.copy[0] == 1 && u.copy[1] == 0); });
    Do(200, [] {});
  });
  Boot("  ... also after the restart", [] {
    hw.tsw[2] = 1;
    Do(200, [] { OK(C().GetImage().bank[MOD_SPRAWL][0].preset[0].knobs[0] == .21f && C().RemoteLoad(1) && C().Playing().knobs[0] == .21f); C().RemoteSlot(0); });
    Do(100, [] { OK(!C().RemoteLoad(1)); });
  });
  Blank();
  Boot("a module moved to another position in two steps keeps its sounds", [] {
    hw.tsw[2] = 1;
    Do(200, [] { C().RemoteKnob(0, .21f); C().RemoteSave(1); });
    Do(100, [] { const uint8_t m[3] = {MOD_SPRAWL, MOD_SPRAWL, MOD_SCHISM}; OK(C().RemoteSetup(m, 0));
                 const uint8_t n[3] = {MOD_SPRAWL, MOD_VESTIGE, MOD_SCHISM}; OK(C().RemoteSetup(n, 0)); OK(C().GetImage().setup.copy[0] == 0);
                 const uint8_t o[3] = {MOD_BORDUN, MOD_SPRAWL, MOD_SCHISM}; OK(C().RemoteSetup(o, 0)); OK(!C().RestartPending()); });
    Do(200, [] {});
  });

  // ---- the editor's line protocol (link.h) ----
  Blank();
  Boot("link: silent until hello, garbage changes nothing, stops when nobody reads", [] {
    static std::string got; static bool busy = false;
    daisy::UsbHandle::sink = [](const uint8_t* d, size_t n) { if (busy) return false; got.append((const char*)d, n); return true; };
    auto say = [](std::string t) { uint32_t n = (uint32_t)t.size(); daisy::UsbHandle::on_receive((uint8_t*)&t[0], &n); };
    Knobs(.4f);
    Do(500, [=] { OK(got.empty()); say("5 k 0 0000803f\n"); });
    Do(100, [=] { OK(got.empty() && C().Playing().knobs[0] == .4f); say("?\n"); });
    Do(50, [=] { OK(got.find("BUILD unified") == 0); got.clear(); say("1 hello\r\n"); });
    Do(1500, [=] { OK(got.find("I 1 ") == 0 && got.find("\nB 53 ") != std::string::npos && got.find("\nP 1 0 0 0 ") != std::string::npos); got.clear(); say("2 k 0 0000003f\n"); });
    Do(100, [=] { OK(C().Playing().knobs[0] == .5f && got.find("P 2 0 0 0 0000003f") == 0); got.clear();
      say("3 k 0 0000c07f\n4 k 0 000000bf\n5 k 7 0000003f\n6 k 0 00\n7 save 3\n8 slot 9\n9 setup 1 2 99 0\n10 play zz\n11 sens 6 99\n12 rend 0\n13 rsound 1 00\n"); });
    Do(100, [=] { OK(C().Playing().knobs[0] == .5f && !C().RestartPending() && got.find("P 13 ") != std::string::npos && got.find("E 13 rsound") != std::string::npos); });
    for (int k = 0; k < 400; k++) Do(10, [=] {                         // random bytes and mangled commands
      static std::mt19937 r{9}; static const char* const V[] = {"k", "s", "slot", "load", "play", "sens", "setup", "meter", "rbegin", "rsetup", "rsound", "rend", "save", "hello", "\xff\x00", "?"};
      std::string t; for (int i = 0; i < 6; i++) { t += std::to_string(r() % 100) + " " + V[r() % 16]; for (unsigned a = r() % 5; a--;) { t += " "; if (r() % 2) t += std::to_string((int)(r() % 12) - 2); else for (unsigned h = r() % 90; h--;) t += "0123456789abcdefg"[r() % 17]; } t += r() % 9 ? "\n" : ""; }
      say(t); });
    Do(200, [=] { OK(C().GetImage().setup.Valid()); say("\n900 hello\n"); });
    Do(1500, [=] { OK(got.find("P 900 ") != std::string::npos); busy = true; hw.knob[1] = .9f; say("901 meter 1\n"); });
    Do(1500, [=] { busy = false; got.clear(); });
    Do(500, [=] { OK(got.empty()); });
  });
  Boot("link: a backup comes back complete", [] {
    static std::string got; static std::vector<std::string> back; static int n = 1000;
    daisy::UsbHandle::sink = [](const uint8_t* d, size_t k) { got.append((const char*)d, k); return true; };
    auto say = [](std::string t) { uint32_t k = (uint32_t)t.size(); daisy::UsbHandle::on_receive((uint8_t*)&t[0], &k); };
    Do(200, [=] { C().RemoteKnob(2, .77f); C().RemoteSave(2); say("\n1 hello\n"); });
    Do(1500, [=] { std::string l; for (char c : got) { if (c != '\n') { l += c; continue; } if (l[0] == 'U') back.insert(back.begin(), "rsetup" + l.substr(1)); if (l[0] == 'B') back.push_back("rsound" + l.substr(1)); l.clear(); } OK(back.size() == 55); });
    Do(10, [=] { C().RemoteKnob(2, .1f); C().RemoteSave(2); C().RemoteSens(MOD_COUNT, 7); say("2 rbegin\n"); });
    for (int i = 0; i < 55; i++) Do(10, [=] { say(std::to_string(n++) + " " + back[(size_t)i] + "\n"); });
    Do(20, [=] { OK(C().GetImage().bank[MOD_BORDUN][0].preset[1].knobs[2] == .1f); say("2000 rend 54\n"); });
    Do(100, [=] { OK(C().GetImage().bank[MOD_BORDUN][0].preset[1].knobs[2] == .77f && C().GetImage().setup.sens_all == 0 && C().RemoteLoad(2) && C().Playing().knobs[2] == .77f); });
    Do(300, [] {});
  });
  Boot("  ... and is stored", [] { Do(200, [] { OK(C().GetImage().bank[MOD_BORDUN][0].preset[1].knobs[2] == .77f); }); });

  // Power cuts: preset 1 = .3 is stored; saving .6 over it is cut after n bytes.
  int lost = 0, old_n = 0, new_n = 0, cuts = 0;
  Blank();
  auto save = [](float v) { return [v] { Knobs(v); hw.tsw[2] = 0; Do(200, [v] { for (int i = 0; i < 6; i++) C().RemoteKnob(i, v); C().RemoteSave(1); }); Do(200, [] {}); }; };
  Boot(nullptr, save(.3f)); Boot(nullptr, save(.3f));
  const std::vector<uint8_t> base(flash, flash + 0x40000);
  for (long n = 0; n < 7000; n += 97) {
    memcpy(flash, base.data(), base.size()); cuts++;
    Boot(nullptr, save(.6f), n);
    if (Boot(nullptr, [] { Do(200, [] { const Sound& p = C().GetImage().bank[MOD_BORDUN][0].preset[0]; OK(p.valid && (p.knobs[0] == .3f || p.knobs[0] == .6f)); }); })) lost++;
    struct P { void Read(uint32_t o, void* d, size_t m) { memcpy(d, flash + o, m); } void Write(uint32_t, void*, size_t) {} } port;
    HarnessStore<P> st(port); Image im;
    if (!st.Load(im)) lost++;
    else if (im.bank[MOD_BORDUN][0].preset[0].knobs[0] == .3f) old_n++;
    else if (im.bank[MOD_BORDUN][0].preset[0].knobs[0] == .6f) new_n++; else lost++;
  }
  printf("%s  power cut while saving, %d places: old sound %d x, new sound %d x, lost %d x\n", lost || !old_n || !new_n ? "FAIL" : "ok  ", cuts, old_n, new_n, lost);
  fails += lost || !old_n || !new_n;
  // Garbage in both copies.
  std::mt19937 r{1}; for (int i = 0x30000; i < 0x40000; i++) flash[i] = (uint8_t)r();
  Boot("damaged flash: starts with Bordun / Sprawl / Schism", [] { Do(200, [] { OK(!strcmp(Mod(0), "bordun") && !strcmp(Mod(2), "schism")); }); });
  printf(fails ? "%d FAILED\n" : "ALL OK\n", fails);
  return fails != 0;
}
