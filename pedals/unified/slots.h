#pragma once
//
// Creates the chosen modules in the arena. Shared by the firmware (main.cpp)
// and the host A/B (tools/host/unified_ab.cpp).
//
// The same module on several slots = ONE engine: two would not fit.
// Requires prelude.h.

static constexpr int kSlots = 3;

struct SlotSet {
  const ModuleInfo* info[kSlots] = {};
  Module*           mod[kSlots]  = {};
  void            (*shared_update)() = nullptr;
  size_t            used = 0;

  // false = the arena is too small (cannot happen with kArenaBytes).
  bool Create(const ModuleId (&ids)[kSlots], Instrument inst, uint8_t* arena, size_t bytes, float sr) {
    for (int s = 0; s < kSlots; s++) info[s] = kModules[ids[s]][inst];
    for (int s = 0; s < kSlots; s++) {
      if (!info[s]->shared_size || shared_update) continue;
      void* mem = Take(arena, bytes, info[s]->shared_size);
      if (!mem) return false;
      info[s]->shared_create(mem, sr);
      shared_update = info[s]->shared_update;
    }
    for (int s = 0; s < kSlots; s++) {
      for (int o = 0; o < s; o++) if (info[o] == info[s]) mod[s] = mod[o];
      if (mod[s]) continue;
      void* mem = Take(arena, bytes, info[s]->size);
      if (!mem) return false;
      mod[s] = info[s]->create(mem);
      mod[s]->Init(sr);
    }
    return true;
  }

 private:
  void* Take(uint8_t* arena, size_t bytes, size_t n) {
    n = (n + kArenaAlign - 1) & ~(kArenaAlign - 1);
    if (used + n > bytes) return nullptr;
    void* p = arena + used;
    used += n;
    return p;
  }
};
