#pragma once
//
// Unified pedal: the six modules, and how the shell creates the chosen ones.
//
// All module CODE is always in the firmware; only the chosen modules get their
// STATE, in the DTCM arena (g_arena, main.cpp), once at start. Large audio
// buffers (SDRAM, D2) are static per module as before.
//
// Each module lives in its own namespace (modules/mod_*.cpp), see constants.h.
// Requires module.h.

#include <cstddef>

enum ModuleId {
  MOD_BORDUN = 0, MOD_SPRAWL, MOD_SCHISM, MOD_ARMITAGE, MOD_MNEMONIC, MOD_VESTIGE,
  MOD_COUNT
};
enum Instrument { INST_BASS = 0, INST_GUITAR, INST_COUNT };

struct ModuleInfo {
  const char* name;
  size_t      size;                        // bytes of state in the arena
  Module*   (*create)(void* mem);          // placement-new; the shell calls Init()
  bool        own_bypass;                  // FS2 is the module's; false: the shell bypasses
  // Bordun / Schism: one envelope follower + pitch tracker for both, created
  // once before them. size 0 / nullptr = none.
  size_t      shared_size;
  void      (*shared_create)(void* mem, float sr);
  void      (*shared_update)();            // main loop (the YIN pitch search)
};

// Bordun and Schism have a bass and a guitar build (array sizes differ); the
// others point to the same entry twice.
extern const ModuleInfo* const kModules[MOD_COUNT][INST_COUNT];

extern const ModuleInfo kVestigeInfo, kMnemonicInfo, kSprawlInfo, kArmitageInfo;
extern const ModuleInfo kBordunBassInfo, kSchismBassInfo, kBordunGuitarInfo, kSchismGuitarInfo;

// ---- Arena budget (bytes on the pedal) --------------------------------------
// Upper bounds per module, checked against sizeof in each wrapper; the arena is
// the largest possible choice of three different modules.
static constexpr size_t kArenaAlign = 32;
static constexpr size_t kBudget[MOD_COUNT] = {
  /* bordun */ 384, /* sprawl */ 16128, /* schism */ 12416, /* armitage */ 25600,
  /* mnemonic */ 12992, /* vestige */ 43712 };
static constexpr size_t kSharedBudget = 4224;

static constexpr size_t TrioBytes(int a, int b, int c) {
  return kBudget[a] + kBudget[b] + kBudget[c] +
         ((a == MOD_BORDUN || a == MOD_SCHISM || b == MOD_BORDUN || b == MOD_SCHISM ||
           c == MOD_BORDUN || c == MOD_SCHISM) ? kSharedBudget : 0);
}
static constexpr size_t LargestTrio() {
  size_t m = 0;
  for (int a = 0; a < MOD_COUNT; a++)
    for (int b = a + 1; b < MOD_COUNT; b++)
      for (int c = b + 1; c < MOD_COUNT; c++)
        if (TrioBytes(a, b, c) > m) m = TrioBytes(a, b, c);
  return m;
}
#if defined(__arm__)
static constexpr size_t kArenaBytes = LargestTrio();
#define UNIFIED_CHECK_BUDGET(bytes, budget) \
  static_assert((bytes) <= (budget), "module state grew: raise its budget in registry.h")
#else
static constexpr size_t kArenaBytes = 2 * LargestTrio();   // host: 64-bit pointers
#define UNIFIED_CHECK_BUDGET(bytes, budget) static_assert(true, "")
#endif
