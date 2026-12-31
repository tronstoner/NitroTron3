#pragma once
//
// ChronoTron3 — stored sounds, presets and the both-footswitch gestures.
// Behaviour: docs/HARNESS_CONCEPT.md. Times and thresholds: constants.h.
//
//   PresetCore   all logic, no hardware: one Tick() per control tick with the
//                raw inputs and the time, then AfterControls(). Runs on a host.
//   PresetLayer  the ControlSurface the modules (and the K6 mix) read: the
//                active mode's current sound instead of the knob positions, and
//                footswitch edges CT3_FS_PAIR_MS late, so two presses that
//                belong together never reach a module.
//   PresetStore  two alternating flash copies; the newest intact one is loaded.
//
// Threads: everything runs in the main loop except Knob(), which the audio
// callback reads for K6.
//
// Requires daisy.h + hothouse.h + control_surface.h + module.h before this file.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "constants.h"

static constexpr int CT3_PRESETS = 2;   // per mode, one per footswitch

// One sound. Stored in flash byte by byte: no padding.
struct Ct3Sound {
  float        knobs[6] = {};
  ModuleExtras x;
  uint8_t      sw1 = 0, sw2 = 0;
  uint8_t      valid = 0;               // 0 = never used / empty preset
  uint8_t      pad = 0;
};
static_assert(sizeof(Ct3Sound) == 40, "stored layout: raise CT3_FLASH_VERSION");

struct Ct3Image {
  Ct3Sound cur[CT3_MODE_COUNT];         // preset zero: the working sound, saves itself
  Ct3Sound preset[CT3_MODE_COUNT][CT3_PRESETS];
};
static_assert(std::is_trivially_copyable<Ct3Image>::value, "stored as bytes");

// ---------------------------------------------------------------------------
class PresetCore {
 public:
  struct Input {
    uint32_t        now;
    float           knob[6];            // physical
    int             sw[3];              // physical
    FootswitchEvent fs[2];              // physical
    bool            boot_held;          // both held for the bootloader time
  };

  void SetImage(const Ct3Image& img) {
    img_ = img;
    for (int m = 0; m < CT3_MODE_COUNT; m++) {
      seen_[m] = written_[m] = work_[m] = img_.cur[m];
      slot_[m] = 0;                                    // always starts on zero
    }
  }
  const Ct3Image& Image() const { return img_; }

  // Start of a control tick, before the module's Controls().
  void Tick(const Input& in) {
    if (!ready_) {
      if (++ticks_ >= CT3_SETTLE_TICKS) { EnterMode(in); ready_ = true; }
    } else {
      Track(in);
      if (in.sw[2] != mode_) EnterMode(in);
    }
    Gestures(in);
    for (int f = 0; f < 2; f++) Deliver(f, in.now);
  }

  // After the module's Controls(): its extras belong to the current sound.
  void AfterControls(uint32_t now, const ModuleExtras& x) {
    Ct3Sound& c = work_[mode_];
    c.x = x;
    if (save_side_ >= 0) c.valid = 1;
    if (slot_[mode_] == 0) img_.cur[mode_] = c;        // on zero: every change is kept
    if (save_side_ >= 0) {
      img_.preset[mode_][save_side_] = c;
      slot_[mode_] = save_side_ + 1;                   // now on the preset just saved
      save_side_ = -1;
      write_ = true;
    }
    const Ct3Sound& z = img_.cur[mode_];
    if (Differs(z, seen_[mode_])) { seen_[mode_] = z; last_change_ = now; }
    if (state_ == kClosed && !any_down_ && now - last_press_ >= CT3_AUTOSAVE_IDLE_MS &&
        now - last_change_ >= CT3_AUTOSAVE_IDLE_MS) {
      for (int m = 0; m < CT3_MODE_COUNT; m++)
        if (Differs(img_.cur[m], written_[m])) write_ = true;
    }
  }

  bool Ready() const { return ready_; }
  int  Mode()  const { return mode_; }
  bool Open()  const { return state_ == kOpen; }
  const Ct3Sound& Sound() const { return work_[mode_]; }
  bool  Live(int i)   const { return live_[i]; }
  float Stored(int i) const { return work_[mode_].knobs[i]; }
  const FootswitchEvent& Foot(int f) const { return out_[f]; }

  // One-shot: a preset (or zero) was loaded, put the module's extras back.
  bool TakeRestore() { const bool r = restore_; restore_ = false; return r; }
  // One-shot: Image() has to be written to flash now.
  bool TakeWrite() {
    if (!write_) return false;
    write_ = false;
    for (int m = 0; m < CT3_MODE_COUNT; m++) written_[m] = img_.cur[m];
    return true;
  }

  // False = the LEDs are the module's.
  bool Leds(uint32_t now, float* l1, float* l2) {
    if (state_ == kOpen) {
      const bool second = ((now - open_ms_) / CT3_LED_OPEN_MS) & 1u;
      *l1 = second ? 0.f : 1.f;
      *l2 = second ? 1.f : 0.f;
      return true;
    }
    if (conf_ == kNone) return false;
    if (now - conf_end_ms_ >= (conf_ == kLoaded ? CT3_LED_LOADED_MS : CT3_LED_SAVED_MS)) { conf_ = kNone; return false; }
    const float on = (conf_ == kLoaded || (((now - conf_ms_) / CT3_LED_SAVED_BLINK_MS) & 1u) == 0) ? 1.f : 0.f;
    *l1 = (conf_side_ != 1) ? on : 0.f;
    *l2 = (conf_side_ != 0) ? on : 0.f;
    return true;
  }

 private:
  enum State { kClosed, kPairing, kOpen };     // kPairing: both pressed, waiting for both up
  enum Confirm { kNone, kLoaded, kSaved };
  static constexpr int kBoth = 2;              // conf_side_: both LEDs (preset zero)

  // ---- Current sound ------------------------------------------------------
  void Track(const Input& in) {
    Ct3Sound& c = work_[mode_];
    for (int i = 0; i < 6; i++) {
      if (live_[i]) {
        c.knobs[i] = in.knob[i];
      } else if (fabsf(in.knob[i] - snap_[i]) > CT3_KNOB_TAKEOVER) {
        c.knobs[i] = in.knob[i];
        live_[i] = true;
      }
    }
    if (in.sw[0] != hw_sw_[0]) c.sw1 = (uint8_t)in.sw[0];
    if (in.sw[1] != hw_sw_[1]) c.sw2 = (uint8_t)in.sw[1];
    hw_sw_[0] = in.sw[0]; hw_sw_[1] = in.sw[1];
    if (!c.valid && in.now - entered_ms_ >= CT3_MODE_USED_MS) c.valid = 1;
  }

  // Remember where the controls stand; `live` = follow them, else hold the
  // stored values until a control is moved from here.
  void Snapshot(const Input& in, bool live) {
    for (int i = 0; i < 6; i++) { snap_[i] = in.knob[i]; live_[i] = live; }
    hw_sw_[0] = in.sw[0]; hw_sw_[1] = in.sw[1];
  }

  void EnterMode(const Input& in) {
    int m = in.sw[2];
    if (m < 0 || m >= CT3_MODE_COUNT) m = 0;
    Ct3Sound& c = work_[m];
    if (!c.valid) {                            // never used: the physical positions
      for (int i = 0; i < 6; i++) c.knobs[i] = in.knob[i];
      c.sw1 = (uint8_t)in.sw[0]; c.sw2 = (uint8_t)in.sw[1];
    }
    Snapshot(in, !c.valid);
    mode_ = m;
    entered_ms_ = in.now;
  }

  // A change worth writing: not ADC jitter, not `aux`.
  static bool Differs(const Ct3Sound& a, const Ct3Sound& b) {
    if (a.valid != b.valid) return true;
    if (!a.valid) return false;
    for (int i = 0; i < 6; i++)
      if (fabsf(a.knobs[i] - b.knobs[i]) > CT3_AUTOSAVE_KNOB_EPS) return true;
    return a.sw1 != b.sw1 || a.sw2 != b.sw2 || a.x.tempo != b.x.tempo ||
           a.x.sel[0] != b.x.sel[0] || a.x.sel[1] != b.x.sel[1];
  }

  // ---- Footswitch gestures --------------------------------------------------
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
        if (fs[f].rising && has_rise_[1 - f] && fs[f].edge_ms - rise_ms_[1 - f] <= CT3_FS_PAIR_MS) pair = true;
      if (pair) {
        // Both presses disappear: nothing younger than CT3_FS_PAIR_MS has been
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
        if (fs[f].down && !overlap_ && in.now - press_ms_[f] >= CT3_PRESET_SAVE_HOLD_MS) {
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
          if (fs[f].edge_ms - press_ms_[f] >= CT3_PRESET_SAVE_HOLD_MS) Save(in.now, f);
          else Load(in, f);
        }
      }
    }
  }

  void Load(const Input& in, int side) {
    const Ct3Sound& p = img_.preset[mode_][side];
    if (!p.valid) return;                              // empty: stays open
    work_[mode_] = p;
    slot_[mode_] = side + 1;
    Snapshot(in, false);
    restore_ = true;
    Close(in.now, kLoaded, side);
  }

  // Back to preset zero. Already there: nothing changes.
  void LoadZero(const Input& in) {
    if (slot_[mode_] != 0) {
      work_[mode_] = img_.cur[mode_];
      slot_[mode_] = 0;
      Snapshot(in, false);
      restore_ = true;
    }
    Close(in.now, kLoaded, kBoth);
  }

  void Save(uint32_t now, int side) {
    save_side_ = side;                                 // stored in AfterControls()
    Close(now, kSaved, side);
  }

  void Close(uint32_t now, Confirm c, int side) {
    state_ = kClosed;
    conf_ = c; conf_side_ = side; conf_ms_ = conf_end_ms_ = now;
  }

  // ---- Delayed edges to the module ------------------------------------------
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
    if (n_[f] > 0 && now - q_[f][0].ms >= CT3_FS_PAIR_MS) {
      const Edge e = q_[f][0];
      n_[f]--;
      for (int i = 0; i < n_[f]; i++) q_[f][i] = q_[f][i + 1];
      o.down = e.down;
      o.rising = e.down; o.falling = !e.down;
      o.edge_ms = e.ms + CT3_FS_PAIR_MS;
    }
    o.held_ms = 0;
    if (o.down) {
      // Never longer than the press was, even if its release is delivered late.
      uint32_t end = now;
      if (n_[f] > 0 && (int32_t)(now - (q_[f][0].ms + CT3_FS_PAIR_MS)) > 0) end = q_[f][0].ms + CT3_FS_PAIR_MS;
      o.held_ms = end - o.edge_ms;
    }
  }

  // ---- State ------------------------------------------------------------------
  Ct3Image img_;
  Ct3Sound work_[CT3_MODE_COUNT];        // what plays: zero, or a loaded preset with its temporary changes
  int      slot_[CT3_MODE_COUNT] = {};   // where it comes from: 0 = zero, 1 / 2 = preset. Not stored
  Ct3Sound seen_[CT3_MODE_COUNT];        // last state that counted as a change
  Ct3Sound written_[CT3_MODE_COUNT];     // what flash holds
  volatile int  mode_ = 0;
  volatile bool live_[6] = {true, true, true, true, true, true};
  volatile bool ready_ = false;
  int      ticks_ = 0;
  float    snap_[6] = {};
  int      hw_sw_[2] = {0, 0};
  uint32_t entered_ms_ = 0;
  uint32_t last_change_ = 0, last_press_ = 0;
  bool     restore_ = false, write_ = false;
  int      save_side_ = -1;

  State    state_ = kClosed;
  bool     any_down_ = false, boot_ = false, overlap_ = false;
  uint32_t rise_ms_[2] = {0, 0}, press_ms_[2] = {0, 0};
  bool     has_rise_[2] = {false, false};
  uint32_t open_ms_ = 0;
  Confirm  conf_ = kNone;
  int      conf_side_ = 0;
  uint32_t conf_ms_ = 0, conf_end_ms_ = 0;   // blink phase from / display time from
  bool     swallow_[2] = {false, false}; // still down from a save

  Edge     q_[2][kQueue] = {};
  int      n_[2] = {0, 0};
  bool     q_down_[2] = {false, false};  // level after the last queued edge
  FootswitchEvent out_[2];
};

// ---------------------------------------------------------------------------
class PresetLayer : public ControlSurface {
 public:
  void SetImage(const Ct3Image& img)  { core_.SetImage(img); }
  const Ct3Image& Image() const       { return core_.Image(); }

  // Replaces ControlSurface::Tick(); once per control tick.
  void Tick(uint32_t tick_ms) {
    ControlSurface::Tick(tick_ms);
    PresetCore::Input in;
    in.now = System::GetNow();
    for (int i = 0; i < 6; i++) in.knob[i] = ControlSurface::Knob(i);
    for (int i = 0; i < 3; i++) in.sw[i]   = ControlSurface::Switch(i);
    for (int i = 0; i < 2; i++) in.fs[i]   = ControlSurface::Foot(i);
    in.boot_held = BothHeld(CT3_BOOTLOADER_HOLD_MS);
    core_.Tick(in);
  }
  void AfterControls(const ModuleExtras& x) { core_.AfterControls(System::GetNow(), x); }

  bool Ready() const { return core_.Ready(); }
  int  Mode()  const { return core_.Mode(); }
  const Ct3Sound& Sound() const { return core_.Sound(); }
  bool TakeRestore() { return core_.TakeRestore(); }
  bool TakeWrite()   { return core_.TakeWrite(); }

  // The raw footswitches, whatever the skew between the two presses.
  bool BootloaderHold() const { return BothHeld(CT3_BOOTLOADER_HOLD_MS) && !core_.Open(); }

  void DrawLeds(daisy::Led& led1, daisy::Led& led2) {
    float a, b;
    if (core_.Leds(System::GetNow(), &a, &b)) { led1.Set(a); led2.Set(b); }
  }

  // What the modules and the K6 mix read. A live knob is the hardware value at
  // the time of the call; SW3 is always physical.
  float Knob(int i) const override {
    return (!core_.Ready() || core_.Live(i)) ? ControlSurface::Knob(i) : core_.Stored(i);
  }
  int Switch(int s) const override {
    if (s == 2 || !core_.Ready()) return ControlSurface::Switch(s);
    return s == 0 ? core_.Sound().sw1 : core_.Sound().sw2;
  }
  const FootswitchEvent& Foot(int f) const override { return core_.Foot(f); }

 private:
  PresetCore core_;
};

// ---------------------------------------------------------------------------
// Port: void Read(uint32_t offset, void* dst, size_t) and
//       void Write(uint32_t offset, void* src, size_t) (erases first).
template <class Port>
class PresetStore {
 public:
  explicit PresetStore(Port& port) : port_(port) {}

  // The newest intact copy; false = none (img untouched).
  bool Load(Ct3Image& img) {
    Record r;
    newest_ = -1;
    for (int i = 0; i < 2; i++) {
      port_.Read(CT3_FLASH_OFFSETS[i], &r, sizeof(r));
      if (!Intact(r) || (newest_ >= 0 && (int32_t)(r.seq - seq_) <= 0)) continue;
      newest_ = i;
      seq_ = r.seq;
      img = r.img;
    }
    return newest_ >= 0;
  }

  // Overwrites the older copy, so the newer one survives a power cut. A copy
  // that does not read back intact is not counted as the newest.
  void Write(const Ct3Image& img) {
    const int to = (newest_ == 0) ? 1 : 0;
    Record r;
    r.magic = kMagic; r.version = CT3_FLASH_VERSION; r.seq = seq_ + 1; r.img = img;
    r.crc = Crc(r);
    port_.Write(CT3_FLASH_OFFSETS[to], &r, sizeof(r));
    Record back;
    port_.Read(CT3_FLASH_OFFSETS[to], &back, sizeof(back));
    if (Intact(back) && back.seq == r.seq) { newest_ = to; seq_ = r.seq; }
  }

 private:
  static constexpr uint32_t kMagic = 0x50335443;   // "CT3P"
  struct Record {
    uint32_t magic, version, seq;
    Ct3Image img;
    uint32_t crc;                                  // CRC-32 of everything before it
  };
  static_assert(sizeof(Record) == 16 + sizeof(Ct3Image), "no padding");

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
    return r.magic == kMagic && r.version == CT3_FLASH_VERSION && r.crc == Crc(r);
  }

  Port&    port_;
  int      newest_ = -1;
  uint32_t seq_ = 0;
};
