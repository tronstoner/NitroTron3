// unified_ab.cpp — bit-exact A/B: every module of the unified pedal against the
// same module compiled the way its source pedal compiles it.
//
//   -DREF_VESTIGE | _MNEMONIC | _SPRAWL | _ARMITAGE | _BORDUN | _SCHISM
//        reference: that pedal's constants / module.h, static instance (add
//        -DNT3_INSTRUMENT_GUITAR for the guitar profile)
//   -DUNI  the unified pedal's wrappers + arena (slots.h), linked together:
//        <prog> out.f32 <module> <bass|guitar> <other,other>
//   (none) compare two renders
//
// One script for all: plucked strings (Karplus-Strong, no sines), every SW1 x
// SW2 with K1..K5 sweeps, FS1 taps and holds, FS2 holds (freeze, record, panic),
// and a leave / re-enter of the module. Output: the block after PreProcess and
// the module's wet block. Run by tools/host/run.sh.
// Limits: host floats, no flush-to-zero; says nothing about CPU or memory.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

#if defined(UNI)
#include "prelude.h"
#include "slots.h"
#elif defined(REF_VESTIGE) || defined(REF_MNEMONIC) || defined(REF_SPRAWL) || defined(REF_ARMITAGE) || \
      defined(REF_BORDUN) || defined(REF_SCHISM)
#define REF 1
#include "daisy.h"
#include "hothouse.h"
#include "control_surface.h"
#include "knob_map.h"
#include "constants.h"
#include "module.h"
#endif
#if defined(REF_VESTIGE)
#include "../../pedals/chronotron3/modules/vestige.h"
static Vestige inst;
#elif defined(REF_MNEMONIC)
#include "../../pedals/chronotron3/modules/mnemonic.h"
static Mnemonic inst;
#elif defined(REF_SPRAWL)
#include "../../pedals/chronotron3/modules/sprawl.h"
static Sprawl inst;
#elif defined(REF_ARMITAGE)
#include "../../pedals/nitrolab/modules/explorer.h"
static Explorer inst;
#elif defined(REF_BORDUN) || defined(REF_SCHISM)
#include "../../pedals/nitrotron3m/nt3_shared.h"
#include "../../pedals/nitrotron3m/modules/bordun.h"
#include "../../pedals/nitrotron3m/modules/schism.h"
static NT3Shared shared;
#ifdef REF_BORDUN
static Bordun inst;
#else
static Schism inst;
#endif
#define REF_NT3 1
#endif

#if defined(UNI) || defined(REF)
uint32_t daisy::System::now_ms = 1000;
static constexpr float SR = 48000.f;

struct Strings {                       // plucked strings, bass register + chords
  std::mt19937 r{7};
  std::vector<float> b[3]; size_t p[3] = {}; float lp[3] = {}; float g[3] = {};
  void Pluck(int v, float hz, float a) {
    b[v].assign((size_t)(SR / hz), 0.f); p[v] = 0; g[v] = a;
    std::uniform_real_distribution<float> d(-1.f, 1.f);
    for (float& x : b[v]) x = d(r);
  }
  float Tick() {
    float s = 0.f;
    for (int v = 0; v < 3; v++) if (!b[v].empty()) {
      float& x = b[v][p[v]]; const float y = x;
      lp[v] += 0.5f * (y - lp[v]); x = lp[v] * 0.997f;
      p[v] = (p[v] + 1) % b[v].size(); s += y * g[v];
    }
    return s;
  }
};

int main(int argc, char** argv) {
  FILE* f = fopen(argv[1], "wb");
  if (!f) return 2;
#ifdef UNI
  if (argc < 5) return 2;
  ModuleId ids[kSlots] = { MOD_COUNT, MOD_COUNT, MOD_COUNT };
  const char* names[kSlots] = { argv[2], strtok(argv[4], ","), strtok(nullptr, ",") };
  for (int s = 0; s < kSlots; s++)
    for (int m = 0; m < MOD_COUNT; m++) if (!strcmp(names[s], kModules[m][0]->name)) ids[s] = (ModuleId)m;
  alignas(kArenaAlign) static uint8_t arena[kArenaBytes];
  static SlotSet set;
  if (!set.Create(ids, strcmp(argv[3], "guitar") ? INST_BASS : INST_GUITAR, arena, sizeof(arena), SR)) return 3;
  Module& m = *set.mod[0];
#else
  (void)argc;
#ifdef REF_NT3
  shared.env.Init(SR); shared.env.SetCutoff(ENV_LP_CUTOFF_HZ); shared.tracker.Init(SR);
  inst.Attach(&shared);
#endif
  inst.Init(SR);
  Module& m = inst;
#endif
  static ControlSurface cs;
  daisy::Led l1, l2;
  Strings str; std::mt19937 rnd{3};
  std::uniform_real_distribution<float> u(0.f, 1.f);
  static const float hz[] = { 41.2f, 55.f, 73.4f, 98.f, 82.4f, 65.4f, 110.f, 130.8f };
  uint32_t down_at[2] = {};
  m.Activate();
  const int kSegTicks = 180;                         // 1.8 s per SW1 x SW2, two rounds
  for (int t = 0; t < 18 * kSegTicks; t++) {
    const int seg = t / kSegTicks, in = t % kSegTicks;
    if (in == 0) {
      for (int i = 0; i < 6; i++) cs.knob[i] = u(rnd) * 0.968f;
      cs.sw[0] = (seg / 3) % 3; cs.sw[1] = seg % 3;
      if (seg == 9) { m.Deactivate(); m.Activate(); }
    }
    cs.knob[seg % 5] = 0.968f * (float)in / (float)kSegTicks;
    // FS1: two taps, then a hold; FS2: a tap pair (off / on) and one hold.
    bool d[2] = { (in >= 20 && in < 26) || (in >= 60 && in < 66) || (in >= 90 && in < 150),
                  (in >= 70 && in < 74) || (in >= 80 && in < 84) || (seg % 6 == 5 && in >= 155 && in < 176) };
    daisy::System::now_ms += 10;
    for (int k = 0; k < 2; k++) {
      FootswitchEvent& e = cs.fs[k];
      e.rising = d[k] && !e.down; e.falling = !d[k] && e.down; e.down = d[k];
      if (e.rising) down_at[k] = daisy::System::now_ms;
      if (e.rising || e.falling) e.edge_ms = daisy::System::now_ms;
      e.held_ms = e.down ? daisy::System::now_ms - down_at[k] : 0;
    }
    if (t % 25 == 0) { const int n = t / 25; str.Pluck(n % 3, hz[(n * 5 + n / 8) % 8], n % 4 == 3 ? 0.03f : 0.1f); }
    m.Controls(cs, l1, l2);
#ifdef UNI
    if (set.shared_update) set.shared_update();
#elif defined(REF_NT3)
    shared.tracker.Update();
#endif
    for (int b = 0; b < 10; b++) {
      float pre[48], wet[48] = {};
      for (float& x : pre) x = str.Tick();
      m.PreProcess(pre, 48);
      m.Process(pre, wet, 48);
      fwrite(pre, 4, 48, f); fwrite(wet, 4, 48, f);
    }
  }
  fclose(f);
  return 0;
}
#else
static std::vector<uint32_t> Read(const char* p) {
  std::vector<uint32_t> v; FILE* f = fopen(p, "rb"); if (!f) return v;
  uint32_t b[4096]; size_t n;
  while ((n = fread(b, 4, 4096, f)) > 0) v.insert(v.end(), b, b + n);
  fclose(f); return v;
}
int main(int, char** argv) {
  const std::vector<uint32_t> a = Read(argv[1]), b = Read(argv[2]);
  size_t diff = 0, bad = 0; double e = 0;
  if (a.empty() || a.size() != b.size()) { printf("  length differs\n"); return 1; }
  for (size_t i = 0; i < a.size(); i++) {
    float x; memcpy(&x, &a[i], 4);
    if (!std::isfinite(x)) bad++; else if ((i / 48) & 1) e += (double)x * x;
    diff += a[i] != b[i];
  }
  const double rms = sqrt(e / (a.size() / 2));
  printf("  %zu samples, %zu differ, %zu non-finite, wet rms %.4f\n", a.size(), diff, bad, rms);
  return (diff || bad || rms < 1e-4) ? 1 : 0;
}
#endif
