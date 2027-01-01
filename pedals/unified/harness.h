#pragma once
//
// Unified pedal — setup, sounds, presets, footswitch gestures, live input.
// Behaviour: docs/HARNESS_CONCEPT.md + docs/UNIFIED_PEDAL_PLAN.md.
//
//   HarnessCore   all logic, no hardware: Tick() once per control tick with the
//                 raw inputs, then AfterControls(). Runs on a host
//                 (tools/host/test_unified_harness.cpp).
//   HarnessStore  two alternating flash copies; the newest intact one counts.
//   (HarnessLayer, the ControlSurface the modules read, is in main.cpp.)
//
// SETUP = which module on which SW3 position, bass / guitar, sensitivity. The
// pedal reads modules and instrument at start only. A changed setup is stored
// and WAITS: nothing in here restarts the pedal, ever.
//
// SOUNDS belong to a module copy (Sprawl, Sprawl 2 ...), not to an SW3 position:
// a module that moves keeps them, one that is taken out gets them back later.
//
// LIVE INPUT (Remote...): what the editor turns goes exactly where a loaded
// preset's values are, so it obeys the same rules; a physical knob or toggle
// takes over again when it is moved. Main loop only.
//
// Threads: main loop, except Live() / Stored(), which the audio callback reads
// for K6.
//
// Requires prelude.h + slots.h.

static constexpr uint32_t H_FS_PAIR_MS       = 60;     // second footswitch within this = "both"; modules get every edge this much later
static constexpr uint32_t H_SAVE_HOLD_MS     = 1500;   // preset mode: held this long = save, at that moment; released earlier = load
static constexpr uint32_t H_LED_OPEN_MS      = 80;     // preset mode open: alternating, time per side
static constexpr uint32_t H_LED_LOADED_MS    = 1000;   // loaded: that side solid (zero: both)
static constexpr uint32_t H_LED_SAVED_MS     = 2000;   // saved: blinks from the save until this long after the release ...
static constexpr uint32_t H_LED_BLINK_MS     = 80;     // ... on and off for this long each
static constexpr float    H_KNOB_TAKEOVER    = 0.02f;  // travel that makes a stored knob live
static constexpr uint32_t H_USED_MS          = 1000;   // a new sound counts as used after this (SW3 passing through does not)
static constexpr int      H_SETTLE_TICKS     = 5;      // control ticks after start until knobs / switches are read
static constexpr uint32_t H_AUTOSAVE_IDLE_MS = 3000;   // quiet time before a changed current sound is written
static constexpr float    H_AUTOSAVE_KNOB_EPS = 0.01f; // knob change that counts (above ADC jitter)
static constexpr int      H_SENS_MAX_DB      = 12;     // sensitivity range, each of "all" and per module
// QSPI. 0x0 NitroTron3, 0x10000 / 0x20000 ChronoTron3 (both left alone), firmware from 0x40000. 4 KB sectors.
static constexpr uint32_t H_FLASH_OFFSETS[2] = {0x30000, 0x38000};
static constexpr uint32_t H_FLASH_VERSION    = 1;

// What a module's controls mean. Raise a module's number when a knob or switch
// changes its job: older presets are then recognisable. Stored with each sound.
static constexpr uint8_t kControlRevision[MOD_COUNT] = {1, 1, 1, 1, 1, 1};

static constexpr int kPresets = 2;            // per module copy, one per footswitch

struct Sound {
  float        knobs[6] = {};
  ModuleExtras x;
  uint8_t      sw1 = 0, sw2 = 0;
  uint8_t      valid = 0;                     // 0 = never used / empty preset
  uint8_t      rev = 0;                       // kControlRevision when it was made
};
static_assert(sizeof(Sound) == 40, "stored layout: raise H_FLASH_VERSION");

struct SoundBank { Sound cur, preset[kPresets]; };   // cur = zero: the working sound, saves itself

struct Setup {
  uint8_t mod[kSlots] = {MOD_BORDUN, MOD_SPRAWL, MOD_SCHISM};   // SW3 UP / MIDDLE / DOWN
  uint8_t inst = INST_BASS;
  int8_t  sens_all = 0;                       // dB, + = reacts to softer playing
  int8_t  sens[MOD_COUNT] = {};
  uint8_t copy[kSlots] = {};                  // which copy of its module's sounds: Sprawl = 0, Sprawl 2 = 1
  uint8_t pad = 0;
  bool Valid() const {
    for (int s = 0; s < kSlots; s++) {
      if (mod[s] >= MOD_COUNT || copy[s] >= kSlots) return false;
      for (int o = 0; o < s; o++) if (mod[o] == mod[s] && copy[o] == copy[s]) return false;
    }
    if (inst >= INST_COUNT || !SensOk(sens_all)) return false;
    for (int m = 0; m < MOD_COUNT; m++) if (!SensOk(sens[m])) return false;
    return true;
  }
  static bool SensOk(int db) { return db >= -H_SENS_MAX_DB && db <= H_SENS_MAX_DB; }
};
static_assert(sizeof(Setup) == 15, "stored layout: raise H_FLASH_VERSION");

struct Image {
  Setup     setup;
  SoundBank bank[MOD_COUNT][kSlots];          // [module][copy]
};
static_assert(std::is_trivially_copyable<Image>::value, "stored as bytes");

// Which copy each slot of a new choice of modules gets, so that sounds stay
// where the player expects them: a slot that keeps its module keeps its copy; a
// module that comes back to the slot where it still runs gets that copy; any
// other takes the lowest free one. A copy without any sounds moves down when a
// lower one is free: a module moved to another slot in two steps keeps its sounds.
static inline void AssignCopies(Setup& n, const Setup& old, const uint8_t* run, const uint8_t* run_copy, const Image& img) {
  constexpr uint8_t kNone = 0xFF;
  const Setup before = old;                   // n and old may be the same object
  auto taken = [&](int slot, int c) {
    for (int o = 0; o < kSlots; o++) if (o != slot && n.mod[o] == n.mod[slot] && n.copy[o] == c) return true;
    return false;
  };
  auto lowest = [&](int slot) { int c = 0; while (taken(slot, c)) c++; return (uint8_t)c; };
  for (int s = 0; s < kSlots; s++) n.copy[s] = (n.mod[s] == before.mod[s]) ? before.copy[s] : kNone;
  for (int s = 0; s < kSlots; s++)
    if (n.copy[s] == kNone && n.mod[s] == run[s] && !taken(s, run_copy[s])) n.copy[s] = run_copy[s];
  for (int s = 0; s < kSlots; s++) if (n.copy[s] == kNone) n.copy[s] = lowest(s);
  for (int s = 0; s < kSlots; s++) {
    const SoundBank& b = img.bank[n.mod[s]][n.copy[s]];
    const uint8_t c = lowest(s);
    if (!b.cur.valid && !b.preset[0].valid && !b.preset[1].valid && c < n.copy[s]) n.copy[s] = c;
  }
}

// ---------------------------------------------------------------------------
class HarnessCore {
 public:
  struct Input {
    uint32_t        now;
    float           knob[6];                  // physical
    int             sw[3];                    // physical
    FootswitchEvent fs[2];                    // physical
    bool            boot_held;                // both held for the bootloader time
  };

  // Before the first Tick: what is stored, and what actually runs (normally
  // img.setup; a build can force other modules).
  void Begin(const Image& img, const uint8_t (&run)[kSlots], uint8_t run_inst) {
    img_ = img;
    run_inst_ = run_inst;
    bool forced = false;
    for (int s = 0; s < kSlots; s++) { run_[s] = run[s]; copy_[s] = img.setup.copy[s]; forced = forced || run[s] != img.setup.mod[s]; }
    if (forced)                               // a build with fixed modules: the first Sprawl = 0, the second = 1
      for (int s = 0; s < kSlots; s++) { copy_[s] = 0; for (int o = 0; o < s; o++) copy_[s] += run_[o] == run_[s]; }
    for (int s = 0; s < kSlots; s++) {
      work_[s] = seen_[s] = written_[s] = Bank(s).cur;
      loaded_[s] = 0;                         // always starts on zero
      heard_[s] = -1;
    }
  }
  const Image& GetImage() const { return img_; }

  // Start of a control tick, before the module's Controls().
  void Tick(const Input& in) {
    last_ = in;
    const int phys = (in.sw[2] >= 0 && in.sw[2] < kSlots) ? in.sw[2] : 0;
    if (!ready_) {
      if (++ticks_ >= H_SETTLE_TICKS) { phys_ = want_ = phys; Enter(want_, in); ready_ = true; }
    } else {
      Track(in);
      if (phys != phys_) phys_ = want_ = phys;             // SW3 was moved: it decides
      if (want_ != slot_) Enter(want_, in);
    }
    Gestures(in);
    for (int f = 0; f < 2; f++) Deliver(f, in.now);
  }

  // After the module's Controls(): its extras belong to the slot's sound.
  void AfterControls(uint32_t now, const ModuleExtras& x) {
    Sound& c = work_[slot_];
    c.x = x;
    c.rev = kControlRevision[run_[slot_]];
    if (save_side_ >= 0) c.valid = 1;
    if (loaded_[slot_] == 0) Bank(slot_).cur = c;          // on zero: every change is kept
    if (save_side_ >= 0) { Keep(save_side_); save_side_ = -1; }
    const Sound& z = Bank(slot_).cur;
    if (Differs(z, seen_[slot_])) { seen_[slot_] = z; last_change_ = now; }
    if (sens_changed_) { sens_changed_ = false; sens_unsaved_ = true; last_change_ = now; }
    if (state_ == kClosed && !any_down_ && now - last_press_ >= H_AUTOSAVE_IDLE_MS &&
        now - last_change_ >= H_AUTOSAVE_IDLE_MS) {
      if (sens_unsaved_) write_ = true;
      for (int s = 0; s < kSlots; s++) if (Differs(Bank(s).cur, written_[s])) write_ = true;
    }
  }

  bool Ready() const { return ready_; }
  int  Slot()  const { return slot_; }
  bool Open()  const { return state_ == kOpen; }
  const Sound& Playing() const { return work_[slot_]; }
  static constexpr int kExample = 3;
  int   Loaded()      const { return loaded_[slot_]; }     // 0 = zero, 1 / 2 = preset, kExample = from the editor
  // The loaded preset / example was changed and not saved.
  bool  Changed() const {
    const int l = loaded_[slot_];
    if (l == 0) return false;
    return Differs(work_[slot_], l == kExample ? example_[slot_] : img_.bank[run_[slot_]][copy_[slot_]].preset[l - 1]);
  }
  const uint8_t* Run() const     { return run_; }
  const uint8_t* RunCopy() const { return copy_; }
  uint8_t        RunInst() const { return run_inst_; }
  // One-shot: the presets stored since the last call, one bit per SoundIndex().
  uint64_t TakeSaved() { const uint64_t s = saved_; saved_ = 0; return s; }
  // Everything not written yet has to go to flash now (before a restart).
  void RequestWrite() { write_ = true; }
  bool  Live(int i)   const { return live_[i]; }
  float Stored(int i) const { return work_[slot_].knobs[i]; }
  const FootswitchEvent& Foot(int f) const { return out_[f]; }

  // Factor on a module's detection thresholds (Module::SetDetect); 1 at 0 dB.
  float Detect(int module) const {
    const int db = img_.setup.sens_all + img_.setup.sens[module];
    return db == 0 ? 1.f : powf(10.f, -(float)db / 20.f);
  }

  // One-shot: put the sound's extras back into the module.
  bool TakeRestore() { const bool r = restore_; restore_ = false; return r; }
  // One-shot: GetImage() has to be written to flash now.
  bool TakeWrite() {
    if (!write_) return false;
    write_ = false; sens_unsaved_ = false;
    for (int s = 0; s < kSlots; s++) written_[s] = Bank(s).cur;
    return true;
  }

  // ---- Live input (editor) --------------------------------------------------
  void RemoteKnob(int i, float v) {
    if (!ready_ || i < 0 || i >= 6 || !(v >= 0.f && v <= 1.f)) return;
    work_[slot_].knobs[i] = v;                             // before `live`: the audio callback reads both
    __asm__ __volatile__("" ::: "memory");
    live_[i] = false;
    snap_[i] = last_.knob[i];
    work_[slot_].valid = 1;
  }
  void RemoteSwitch(int i, int pos) {
    if (!ready_ || i < 0 || i > 1 || pos < 0 || pos > 2) return;
    (i == 0 ? work_[slot_].sw1 : work_[slot_].sw2) = (uint8_t)pos;
    work_[slot_].valid = 1;
  }
  // As if SW3 stood there, until it is moved.
  // Commands may arrive several at a time: each takes effect at once, so the next
  // one finds it done.
  void RemoteSlot(int s) { if (ready_ && s >= 0 && s < kSlots) { want_ = s; if (s != slot_) Enter(s, last_); } }
  // 0 = zero, 1 / 2 = preset. False = empty.
  bool RemoteLoad(int j) {
    if (!ready_ || j < 0 || j > kPresets) return false;
    if (j == 0) { LoadZero(last_); return true; }
    if (!Bank(slot_).preset[j - 1].valid) return false;
    Load(last_, j - 1);
    return true;
  }
  // A sound from outside (example): plays like a loaded preset, overwrites nothing.
  bool RemotePlay(const Sound& s) {
    if (!ready_ || !SoundOk(s)) return false;
    work_[slot_] = s;
    work_[slot_].valid = 1;
    work_[slot_].rev = kControlRevision[run_[slot_]];
    example_[slot_] = work_[slot_];
    loaded_[slot_] = kExample;
    Snapshot(last_, false);
    restore_ = true;
    return true;
  }
  void RemoteSave(int j) {
    if (!ready_ || j < 1 || j > kPresets) return;
    work_[slot_].valid = 1;
    work_[slot_].rev = kControlRevision[run_[slot_]];
    if (loaded_[slot_] == 0) Bank(slot_).cur = work_[slot_];
    Keep(j - 1);
    Close(last_.now, kSaved, j - 1);
  }
  // module = MOD_COUNT: all modules. Heard at once, written when it is quiet.
  void RemoteSens(int module, int db) {
    if (module < 0 || module > MOD_COUNT || !Setup::SensOk(db)) return;
    (module == MOD_COUNT ? img_.setup.sens_all : img_.setup.sens[module]) = (int8_t)db;
    sens_changed_ = true;
  }
  // Stored at once, used from the next start on.
  bool RemoteSetup(const uint8_t (&mod)[kSlots], uint8_t inst) {
    Setup n = img_.setup;
    for (int s = 0; s < kSlots; s++) n.mod[s] = mod[s];
    n.inst = inst;
    for (int s = 0; s < kSlots; s++) if (n.mod[s] >= MOD_COUNT) return false;
    AssignCopies(n, img_.setup, run_, copy_, img_);
    if (!n.Valid()) return false;
    img_.setup = n;
    write_ = true;
    return true;
  }
  // A backup: setup and all sounds at once. The loaded modules play on with their
  // new sounds; other modules / instrument wait for the next start.
  bool RemoteReplace(const Image& img) {
    if (!ready_ || !img.setup.Valid()) return false;
    for (int m = 0; m < MOD_COUNT; m++) for (int c = 0; c < kSlots; c++) {
      const SoundBank& b = img.bank[m][c];
      if (!SoundOk(b.cur) || !SoundOk(b.preset[0]) || !SoundOk(b.preset[1])) return false;
    }
    img_ = img;
    for (int s = 0; s < kSlots; s++) { work_[s] = seen_[s] = Bank(s).cur; loaded_[s] = 0; heard_[s] = -2; }
    Enter(slot_, last_, true);
    restore_ = true;
    write_ = true;
    return true;
  }
  // What a stored or received sound may contain.
  static bool SoundOk(const Sound& s) {
    for (int i = 0; i < 6; i++) if (!(s.knobs[i] >= 0.f && s.knobs[i] <= 1.f)) return false;
    return s.sw1 <= 2 && s.sw2 <= 2 && s.valid <= 1 && s.x.tempo >= 0.f && s.x.tempo < 1e6f && fabsf(s.x.aux) < 1e6f &&
           s.x.sel[0] >= -32 && s.x.sel[0] <= 32 && s.x.sel[1] >= -32 && s.x.sel[1] <= 32;
  }
  static int SoundIndex(int module, int copy, int j) { return (module * kSlots + copy) * (1 + kPresets) + j; }   // j: 0 = zero, 1 / 2
  // The stored setup differs from what runs.
  bool RestartPending() const {
    bool d = img_.setup.inst != run_inst_;
    for (int s = 0; s < kSlots; s++) d = d || img_.setup.mod[s] != run_[s] || img_.setup.copy[s] != copy_[s];
    return d;
  }

  // False = the LEDs are the module's.
  bool Leds(uint32_t now, float* l1, float* l2) {
    if (state_ == kOpen) {
      const bool second = ((now - open_ms_) / H_LED_OPEN_MS) & 1u;
      *l1 = second ? 0.f : 1.f;
      *l2 = second ? 1.f : 0.f;
      return true;
    }
    if (conf_ == kNone) return false;
    if (now - conf_end_ms_ >= (conf_ == kLoaded ? H_LED_LOADED_MS : H_LED_SAVED_MS)) { conf_ = kNone; return false; }
    const float on = (conf_ == kLoaded || (((now - conf_ms_) / H_LED_BLINK_MS) & 1u) == 0) ? 1.f : 0.f;
    *l1 = (conf_side_ != 1) ? on : 0.f;
    *l2 = (conf_side_ != 0) ? on : 0.f;
    return true;
  }

 private:
  enum State { kClosed, kPairing, kOpen };     // kPairing: both pressed, waiting for both up
  enum Confirm { kNone, kLoaded, kSaved };
  static constexpr int kBoth = 2;              // conf_side_: both LEDs (zero)

  SoundBank& Bank(int s) { return img_.bank[run_[s]][copy_[s]]; }

  // ---- The playing sound ----------------------------------------------------
  void Track(const Input& in) {
    Sound& c = work_[slot_];
    for (int i = 0; i < 6; i++) {
      if (live_[i]) {
        c.knobs[i] = in.knob[i];
      } else if (fabsf(in.knob[i] - snap_[i]) > H_KNOB_TAKEOVER) {
        c.knobs[i] = in.knob[i];
        live_[i] = true;
      }
    }
    if (in.sw[0] != hw_sw_[0]) c.sw1 = (uint8_t)in.sw[0];
    if (in.sw[1] != hw_sw_[1]) c.sw2 = (uint8_t)in.sw[1];
    hw_sw_[0] = in.sw[0]; hw_sw_[1] = in.sw[1];
    if (!c.valid && in.now - entered_ms_ >= H_USED_MS) c.valid = 1;
  }

  // Remember where the controls stand; `live` = follow them, else hold the
  // stored values until a control is moved from here.
  void Snapshot(const Input& in, bool live) {
    for (int i = 0; i < 6; i++) { snap_[i] = in.knob[i]; live_[i] = live; }
    hw_sw_[0] = in.sw[0]; hw_sw_[1] = in.sw[1];
  }

  void Enter(int s, const Input& in, bool replaced = false) {
    // A change and the slot change in one tick: the slot being left keeps it.
    if (ready_ && !replaced && loaded_[slot_] == 0) Bank(slot_).cur = work_[slot_];
    Sound& c = work_[s];
    if (!c.valid) {                            // never used: the physical positions
      for (int i = 0; i < 6; i++) c.knobs[i] = in.knob[i];
      c.sw1 = (uint8_t)in.sw[0]; c.sw2 = (uint8_t)in.sw[1];
    }
    // The module's tempo etc. are this slot's unless the engine last played
    // another copy, or nothing yet.
    int e = 0;
    while (run_[e] != run_[s]) e++;            // the engine = the module's first slot
    if (heard_[e] != s && (c.valid || heard_[e] >= 0)) restore_ = true;
    heard_[e] = s;
    Snapshot(in, !c.valid);
    slot_ = s;
    entered_ms_ = in.now;
  }

  // A change worth writing: not ADC jitter, not `aux`.
  static bool Differs(const Sound& a, const Sound& b) {
    if (a.valid != b.valid) return true;
    if (!a.valid) return false;
    for (int i = 0; i < 6; i++)
      if (fabsf(a.knobs[i] - b.knobs[i]) > H_AUTOSAVE_KNOB_EPS) return true;
    return a.sw1 != b.sw1 || a.sw2 != b.sw2 || a.x.tempo != b.x.tempo ||
           a.x.sel[0] != b.x.sel[0] || a.x.sel[1] != b.x.sel[1];
  }

  // ---- Footswitch gestures ----------------------------------------------------
  void Gestures(const Input& in) {
    const FootswitchEvent* fs = in.fs;
    any_down_ = fs[0].down || fs[1].down;
    if (fs[0].rising || fs[1].rising) last_press_ = in.now;
    // The press that saved is still down: its LED time starts at the release.
    for (int f = 0; f < 2; f++)
      if (swallow_[f] && conf_ == kSaved && conf_side_ == f) conf_end_ms_ = in.now;

    if (state_ == kClosed) {
      for (int f = 0; f < 2; f++)
        if (fs[f].rising) { rise_ms_[f] = fs[f].edge_ms; has_rise_[f] = true; }
      bool pair = false;
      for (int f = 0; f < 2; f++)
        if (fs[f].rising && has_rise_[1 - f] && fs[f].edge_ms - rise_ms_[1 - f] <= H_FS_PAIR_MS) pair = true;
      if (pair) {
        // Both presses disappear: nothing younger than H_FS_PAIR_MS has been
        // delivered yet. Older edges stay queued.
        for (int f = 0; f < 2; f++) {
          while (n_[f] > 0 && (int32_t)(q_[f][n_[f] - 1].ms - rise_ms_[f]) >= 0) n_[f]--;
          q_down_[f] = false;
          has_rise_[f] = false;
        }
        state_ = kPairing;
        boot_ = false;
      } else {
        for (int f = 0; f < 2; f++) {
          if (!swallow_[f]) Push(f, fs[f]);
          else if (!fs[f].down) swallow_[f] = false;   // the press that saved, released: not for the module
        }
      }
    } else if (state_ == kPairing) {
      if (in.boot_held) boot_ = true;
      if (!any_down_) {
        state_ = boot_ ? kClosed : kOpen;
        open_ms_ = in.now;
        overlap_ = false;
        conf_ = kNone;
      }
    } else {
      if (fs[0].down && fs[1].down) overlap_ = true;
      for (int f = 0; f < 2; f++)
        if (fs[f].rising) {
          press_ms_[f] = fs[f].edge_ms;
          if (fs[1 - f].falling) overlap_ = true;      // changed over within one tick
        }
      for (int f = 0; f < 2; f++)
        if (fs[f].down && !overlap_ && in.now - press_ms_[f] >= H_SAVE_HOLD_MS) {
          swallow_[f] = true;
          Save(in.now, f);
          return;
        }
      if (!any_down_ && (fs[0].falling || fs[1].falling)) {
        if (overlap_) {
          LoadZero(in);
        } else {
          const int f = fs[0].falling ? 0 : 1;
          // Released in the very tick that completes the hold: still a save.
          if (fs[f].edge_ms - press_ms_[f] >= H_SAVE_HOLD_MS) Save(in.now, f);
          else Load(in, f);
        }
      }
    }
  }

  void Load(const Input& in, int side) {
    const Sound& p = Bank(slot_).preset[side];
    if (!p.valid) return;                              // empty: preset mode stays open
    work_[slot_] = p;
    loaded_[slot_] = side + 1;
    Snapshot(in, false);
    restore_ = true;
    Close(in.now, kLoaded, side);
  }

  // Back to zero. Already there: nothing changes.
  void LoadZero(const Input& in) {
    if (loaded_[slot_] != 0) {
      work_[slot_] = Bank(slot_).cur;
      loaded_[slot_] = 0;
      Snapshot(in, false);
      restore_ = true;
    }
    Close(in.now, kLoaded, kBoth);
  }

  void Keep(int side) {
    Bank(slot_).preset[side] = work_[slot_];
    loaded_[slot_] = side + 1;
    saved_ |= 1ull << SoundIndex(run_[slot_], copy_[slot_], side + 1);
    write_ = true;
  }

  void Save(uint32_t now, int side) {
    save_side_ = side;                                 // stored in AfterControls()
    Close(now, kSaved, side);
  }

  void Close(uint32_t now, Confirm c, int side) {
    // Closed from the editor while a foot is down in preset mode: that press
    // is not for the module either.
    if (state_ == kOpen) for (int f = 0; f < 2; f++) if (last_.fs[f].down) swallow_[f] = true;
    state_ = kClosed;
    conf_ = c; conf_side_ = side; conf_ms_ = conf_end_ms_ = now;
  }

  // ---- Delayed edges to the module ----------------------------------------------
  struct Edge { uint32_t ms; bool down; };
  static constexpr int kQueue = 16;      // one edge per tick at most: 60 ms / 10 ms + reserve

  void Push(int f, const FootswitchEvent& e) {
    if (e.down == q_down_[f]) return;
    q_down_[f] = e.down;
    if (n_[f] == kQueue) { n_[f]--; return; }          // full: this edge cancels the one before it
    q_[f][n_[f]++] = Edge{e.edge_ms, e.down};
  }

  // At most one edge per tick, as from the hardware; edge_ms is exact anyway.
  void Deliver(int f, uint32_t now) {
    FootswitchEvent& o = out_[f];
    o.rising = o.falling = false;
    if (n_[f] > 0 && now - q_[f][0].ms >= H_FS_PAIR_MS) {
      const Edge e = q_[f][0];
      n_[f]--;
      for (int i = 0; i < n_[f]; i++) q_[f][i] = q_[f][i + 1];
      o.down = e.down;
      o.rising = e.down; o.falling = !e.down;
      o.edge_ms = e.ms + H_FS_PAIR_MS;
    }
    o.held_ms = 0;
    if (o.down) {
      // Never longer than the press was, even if its release is delivered late.
      uint32_t end = now;
      if (n_[f] > 0 && (int32_t)(now - (q_[f][0].ms + H_FS_PAIR_MS)) > 0) end = q_[f][0].ms + H_FS_PAIR_MS;
      o.held_ms = end - o.edge_ms;
    }
  }

  // ---- State ----------------------------------------------------------------------
  Image    img_;
  uint8_t  run_[kSlots] = {MOD_BORDUN, MOD_SPRAWL, MOD_SCHISM};   // the modules that were loaded at start
  uint8_t  run_inst_ = INST_BASS;
  uint8_t  copy_[kSlots] = {};
  Sound    work_[kSlots];                // what plays: zero, or a loaded preset with its temporary changes
  int      loaded_[kSlots] = {};         // where it comes from: 0 = zero, 1 / 2 = preset, kExample. Not stored
  Sound    example_[kSlots];             // the example as it was loaded
  int      heard_[kSlots] = {-1, -1, -1};   // [engine] the slot it last played
  Sound    seen_[kSlots];                // last state of zero that counted as a change
  Sound    written_[kSlots];             // what flash holds
  Input    last_ = {};
  volatile int  slot_ = 0;
  volatile bool live_[6] = {true, true, true, true, true, true};
  volatile bool ready_ = false;
  int      phys_ = 0, want_ = 0;
  int      ticks_ = 0;
  float    snap_[6] = {};
  int      hw_sw_[2] = {0, 0};
  uint32_t entered_ms_ = 0;
  uint32_t last_change_ = 0, last_press_ = 0;
  bool     restore_ = false, write_ = false, sens_changed_ = false, sens_unsaved_ = false;
  int      save_side_ = -1;
  uint64_t saved_ = 0;

  State    state_ = kClosed;
  bool     any_down_ = false, boot_ = false, overlap_ = false;
  uint32_t rise_ms_[2] = {0, 0}, press_ms_[2] = {0, 0};
  bool     has_rise_[2] = {false, false};
  uint32_t open_ms_ = 0;
  Confirm  conf_ = kNone;
  int      conf_side_ = 0;
  uint32_t conf_ms_ = 0, conf_end_ms_ = 0;   // blink phase from / display time from
  bool     swallow_[2] = {false, false};     // still down from a save

  Edge     q_[2][kQueue] = {};
  int      n_[2] = {0, 0};
  bool     q_down_[2] = {false, false};      // level after the last queued edge
  FootswitchEvent out_[2];
};

// ---------------------------------------------------------------------------
// Port: void Read(uint32_t offset, void* dst, size_t) and
//       void Write(uint32_t offset, void* src, size_t) (erases first).
template <class Port>
class HarnessStore {
 public:
  explicit HarnessStore(Port& port) : port_(port) {}

  // The newest intact copy; false = none (img untouched).
  bool Load(Image& img) {
    Record r;
    newest_ = -1;
    for (int i = 0; i < 2; i++) {
      port_.Read(H_FLASH_OFFSETS[i], &r, sizeof(r));
      if (!Intact(r) || (newest_ >= 0 && (int32_t)(r.seq - seq_) <= 0)) continue;
      newest_ = i;
      seq_ = r.seq;
      img = r.img;
    }
    return newest_ >= 0;
  }

  // Overwrites the older copy, so the newer one survives a power cut. A copy
  // that does not read back intact is not counted as the newest.
  void Write(const Image& img) {
    const int to = (newest_ == 0) ? 1 : 0;
    Record r;
    r.magic = kMagic; r.version = H_FLASH_VERSION; r.seq = seq_ + 1; r.img = img;
    r.crc = Crc(r);
    const uint32_t seq = r.seq;
    port_.Write(H_FLASH_OFFSETS[to], &r, sizeof(r));
    port_.Read(H_FLASH_OFFSETS[to], &r, sizeof(r));
    if (Intact(r) && r.seq == seq) { newest_ = to; seq_ = seq; }
  }

 private:
  static constexpr uint32_t kMagic = 0x3154554Eu;      // "NUT1"
  struct Record {
    uint32_t magic, version, seq;
    Image    img;
    uint32_t crc;                                      // CRC-32 of everything before it
  };
  static_assert(sizeof(Record) == 16 + sizeof(Image), "no padding");
  static_assert(sizeof(Record) <= H_FLASH_OFFSETS[1] - H_FLASH_OFFSETS[0], "the two copies must not overlap");

  static uint32_t Crc(const Record& r) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&r);
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < offsetof(Record, crc); i++) {
      c ^= p[i];
      for (int b = 0; b < 8; b++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
  }
  static bool Intact(const Record& r) {
    return r.magic == kMagic && r.version == H_FLASH_VERSION && r.crc == Crc(r) && r.img.setup.Valid();
  }

  Port&    port_;
  int      newest_ = -1;
  uint32_t seq_ = 0;
};

// ---------------------------------------------------------------------------
// First start: take over ChronoTron3's sounds (read only, its flash stays).
namespace ct3 {
#include "../chronotron3/constants.h"
#include "../chronotron3/preset_layer.h"
}  // namespace ct3

template <class Port>
static bool TakeOverChronoTron3(Port& port, Image& img) {
  ct3::Ct3Image old;
  ct3::PresetStore<Port> store(port);
  if (!store.Load(old)) return false;
  static constexpr int kTo[ct3::CT3_MODE_COUNT] = {MOD_VESTIGE, MOD_MNEMONIC, MOD_SPRAWL};
  for (int m = 0; m < ct3::CT3_MODE_COUNT; m++) {
    auto conv = [&](const ct3::Ct3Sound& a) {
      Sound b;
      for (int i = 0; i < 6; i++) b.knobs[i] = a.knobs[i];
      b.x = a.x; b.sw1 = a.sw1; b.sw2 = a.sw2; b.valid = a.valid;
      b.rev = kControlRevision[kTo[m]];
      return b;
    };
    SoundBank& to = img.bank[kTo[m]][0];
    to.cur = conv(old.cur[m]);
    for (int j = 0; j < kPresets; j++) to.preset[j] = conv(old.preset[m][j]);
  }
  return true;
}
