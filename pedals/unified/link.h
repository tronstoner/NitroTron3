#pragma once
//
// Unified pedal <-> editor (app/src/lib/link.ts), over the USB serial port.
//
// The pedal is silent until an editor says `hello`, and again when nobody reads
// any more. It has the last word: the editor sends commands, the pedal answers
// with its state. Every command carries a number; the state says which command it
// already includes, so the editor can ignore an answer that is older than what
// the player just did.
//
// Lines of text, '\n' at the end. Sounds and floats are the bytes in memory as
// hex (little endian), so nothing is rounded.
//
//   editor -> pedal:  <n> <command> ...
//     hello                    start; everything is sent once
//     k <i> <float>            knob          s <i> <0..2>     switch 1 / 2
//     slot <0..2>              module switch
//     load <0..2>              zero / preset save <1..2>
//     play <sound>             an example: temporary, like a loaded preset
//     sens <module> <dB>       MOD_COUNT = all modules
//     setup <m> <m> <m> <inst> stored; used from the next start on
//     meter <0|1>              send M lines
//     rbegin / rsetup <setup> / rsound <index> <sound> / rend <number of sounds>
//                              restore a backup: nothing changes before rend
//     restart                  store, then restart
//     update                   store, then wait for new firmware (DFU)
//   pedal -> editor:
//     I <protocol> <version> <m> <c> <m> <c> <m> <c> <inst> <control revision x MOD_COUNT>   what runs
//     U <setup>                what is stored
//     B <index> <sound>        a stored sound; index = HarnessCore::SoundIndex
//     P <n> <slot> <loaded 0..3> <changed> <sound>       what plays; n = last command
//     M <level>                detection level of the playing module, 0.1 dB from its threshold; - = not detecting
//     E <n> <command>          refused
//   `?` -> BUILD line (tools/diag/log.py), `dfu` = update (tools/devtool).
//
// Threads: OnReceive() in the USB interrupt (ring buffer only), the rest in the
// main loop. Never blocks: a line that cannot be sent now is sent later.
//
// Requires harness.h.

#include <cstdio>

static constexpr int      L_PROTOCOL   = 1;
static constexpr uint32_t L_RX_RING    = 1024;   // power of 2; a slow flash write must fit
static constexpr int      L_LINE       = 128;    // longest command
static constexpr int      L_TX         = 512;
static constexpr float    L_KNOB_STEP  = 0.002f; // knob change that is worth telling (above ADC jitter)
static constexpr uint32_t L_PLAY_MS    = 20;     // P at most this often
static constexpr uint32_t L_METER_MS   = 50;
static constexpr uint32_t L_GONE_MS    = 1000;   // nobody reads for this long: silent again

class HarnessLink {
 public:
  enum Action { kNone, kRestart, kUpdate };
  static constexpr int kSounds = MOD_COUNT * kSlots * (1 + kPresets);

  // `staging`: room for one Image, for restoring (may be uninitialised memory).
  void Init(const char* version, const char* git, Image* staging) { version_ = version; git_ = git; staging_ = staging; }

  // USB interrupt.
  void OnReceive(const uint8_t* d, uint32_t n) {
    uint32_t h = head_;
    for (uint32_t i = 0; i < n; i++) {
      if (h - tail_ >= L_RX_RING) { lost_ = true; break; }
      ring_[h++ & (L_RX_RING - 1)] = d[i];
    }
    __asm__ __volatile__("" ::: "memory");
    head_ = h;
  }

  // Main loop, before HarnessLayer::Tick().
  Action Poll(HarnessCore& core) {
    Action a = kNone;
    const uint32_t h = head_;
    __asm__ __volatile__("" ::: "memory");
    while (tail_ != h) {
      const char c = (char)ring_[tail_ & (L_RX_RING - 1)];
      tail_ = tail_ + 1;
      if (c == '\n') {
        line_[len_] = 0;
        if (!skip_ && len_) { const Action x = Line(core); if (x != kNone) a = x; }
        len_ = 0; skip_ = false;
      } else if (c != '\r') {
        if (len_ < L_LINE - 1) line_[len_++] = c; else skip_ = true;
      }
    }
    if (lost_) { lost_ = false; skip_ = true; if (active_) SendAll(); }   // bytes are missing: tell everything again
    return a;
  }

  // Main loop, after AfterControls(). level = Module::DetectLevel().
  // transmit(uint8_t*, size_t) -> bool; the buffer stays untouched until the next success.
  template <class Tx>
  void Send(HarnessCore& core, float level, uint32_t now, Tx transmit) {
    if (const uint64_t saved = core.TakeSaved())
      for (int i = 0; i < kSounds; i++) if (saved >> i & 1) sound_due_[i] = true;
    peak_ = fmaxf(peak_, level);
    if (query_) {
      char* b = tx_[cur_];
      const int n = snprintf(b, L_TX, "BUILD unified %s DIAG %s\r\n", git_, version_);
      if (transmit((uint8_t*)b, (size_t)n)) { query_ = false; cur_ ^= 1; }
      return;
    }
    if (!active_) return;

    const Sound& p = core.Playing();
    if (ack_ != told_ack_ || core.Slot() != told_slot_ || core.Loaded() != told_loaded_ || core.Changed() != told_changed_ || Moved(p, told_)) play_due_ = true;

    out_ = tx_[cur_]; used_ = 0;
    const bool id = id_due_, setup = setup_due_;
    if (id) {
      Put("I %d %s", L_PROTOCOL, version_);
      for (int s = 0; s < kSlots; s++) Put(" %d %d", core.Run()[s], core.RunCopy()[s]);
      Put(" %d", core.RunInst());
      for (int m = 0; m < MOD_COUNT; m++) Put(" %d", kControlRevision[m]);
      Put("\n");
    }
    if (setup) { Put("U "); Hex(&core.GetImage().setup, sizeof(Setup)); Put("\n"); }
    int first = next_sound_, sent[L_TX / 80 + 1], n_sent = 0;
    for (int k = 0; k < kSounds && used_ + 96 < L_TX - 110; k++) {
      const int i = (first + k) % kSounds;
      if (!sound_due_[i]) continue;
      const SoundBank& b = core.GetImage().bank[i / ((1 + kPresets) * kSlots)][(i / (1 + kPresets)) % kSlots];
      const int j = i % (1 + kPresets);
      Put("B %d ", i); Hex(j ? &b.preset[j - 1] : &b.cur, sizeof(Sound)); Put("\n");
      sent[n_sent++] = i;
    }
    bool more = false;
    for (int i = 0, k = 0; i < kSounds && !more; i++) { bool is = false; for (k = 0; k < n_sent; k++) is = is || sent[k] == i; more = sound_due_[i] && !is; }
    // P comes after everything else, so the editor knows it has it all.
    const bool play = play_due_ && !more && now - play_ms_ >= L_PLAY_MS;
    if (play) { Put("P %u %d %d %d ", (unsigned)ack_, core.Slot(), core.Loaded(), (int)core.Changed()); Hex(&p, sizeof(Sound)); Put("\n"); }
    const bool meter = meter_ && now - meter_ms_ >= L_METER_MS;
    if (meter) { if (peak_ < 0.f) Put("M -\n"); else Put("M %d\n", (int)(200.f * log10f(fmaxf(peak_, 1e-4f)))); }
    const bool refused = refused_[0] != 0;
    if (refused) Put("E %s\n", refused_);
    if (!used_) { fail_ms_ = now; return; }

    if (!transmit((uint8_t*)out_, (size_t)used_)) {
      if (now - fail_ms_ >= L_GONE_MS) { active_ = false; meter_ = false; }
      return;
    }
    fail_ms_ = now;
    cur_ ^= 1;
    if (id) id_due_ = false;
    if (setup) setup_due_ = false;
    for (int k = 0; k < n_sent; k++) { sound_due_[sent[k]] = false; next_sound_ = sent[k] + 1; }
    if (play) { play_due_ = false; play_ms_ = now; told_ = p; told_ack_ = ack_; told_slot_ = core.Slot(); told_loaded_ = core.Loaded(); told_changed_ = core.Changed(); }
    if (meter) { meter_ms_ = now; peak_ = -1.f; }
    if (refused) refused_[0] = 0;
  }
  bool Active() const { return active_; }
  // One-shot: a logger has connected (`?`).
  bool TakeAsked() { const bool a = asked_; asked_ = false; return a; }

 private:
  void SendAll() { id_due_ = setup_due_ = play_due_ = true; for (bool& b : sound_due_) b = true; next_sound_ = 0; }

  static bool Moved(const Sound& a, const Sound& b) {
    for (int i = 0; i < 6; i++) if (fabsf(a.knobs[i] - b.knobs[i]) > L_KNOB_STEP) return true;
    return a.sw1 != b.sw1 || a.sw2 != b.sw2 || a.x.tempo != b.x.tempo;
  }

  void Put(const char* text) { while (*text && used_ < L_TX - 1) out_[used_++] = *text++; }
  template <class... A> void Put(const char* f, A... a) {
    const int n = snprintf(out_ + used_, (size_t)(L_TX - used_), f, a...);
    if (n > 0) used_ = (used_ + n < L_TX) ? used_ + n : L_TX - 1;
  }
  void Hex(const void* d, size_t n) {
    static const char* const kHex = "0123456789abcdef";
    const uint8_t* b = (const uint8_t*)d;
    for (size_t i = 0; i < n && used_ + 2 < L_TX; i++) { out_[used_++] = kHex[b[i] >> 4]; out_[used_++] = kHex[b[i] & 15]; }
  }

  // ---- reading a command ----
  static int Digit(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
  // The next word; empty = none left.
  const char* Word() {
    while (*at_ == ' ') at_++;
    const char* w = at_;
    while (*at_ && *at_ != ' ') at_++;
    if (*at_) *at_++ = 0;
    return w;
  }
  bool Int(int* v) {
    const char* w = Word();
    char* e;
    const long n = strtol(w, &e, 10);
    *v = (int)n;
    return *w && !*e && n > -100000 && n < 100000;
  }
  bool Bytes(void* d, size_t n) {
    const char* w = Word();
    if (strlen(w) != 2 * n) return false;
    for (size_t i = 0; i < n; i++) {
      const int a = Digit(w[2 * i]), b = Digit(w[2 * i + 1]);
      if (a < 0 || b < 0) return false;
      ((uint8_t*)d)[i] = (uint8_t)(a << 4 | b);
    }
    return true;
  }
  static bool Is(const char* a, const char* b) { return !strcmp(a, b); }

  Action Line(HarnessCore& core) {
    if (Is(line_, "?")) { query_ = true; asked_ = true; return kNone; }
    if (Is(line_, "dfu")) return kUpdate;
    at_ = line_;
    char* e;
    const char* w = Word();
    const uint32_t n = (uint32_t)strtoul(w, &e, 10);
    if (!*w || *e) return kNone;                             // noise, or the rest of a cut line
    const char* c = Word();
    if (Is(c, "hello")) { active_ = true; meter_ = false; restoring_ = false; refused_[0] = 0; ack_ = n; SendAll(); return kNone; }
    if (!active_) return kNone;
    int i = 0, a = 0, b = 0, d = 0;
    bool ok = false;
    Action act = kNone;
    if (Is(c, "k"))          { float v; ok = Int(&i) && Bytes(&v, 4) && i >= 0 && i < 6 && v >= 0.f && v <= 1.f; if (ok) core.RemoteKnob(i, v); }
    else if (Is(c, "s"))     { ok = Int(&i) && Int(&a) && i >= 0 && i <= 1 && a >= 0 && a <= 2; if (ok) core.RemoteSwitch(i, a); }
    else if (Is(c, "slot"))  { ok = Int(&i) && i >= 0 && i < kSlots; if (ok) core.RemoteSlot(i); }
    else if (Is(c, "load"))  { ok = Int(&i) && core.RemoteLoad(i); }
    else if (Is(c, "save"))  { ok = Int(&i) && i >= 1 && i <= kPresets; if (ok) core.RemoteSave(i); }
    else if (Is(c, "play"))  { Sound s; ok = Bytes(&s, sizeof(s)) && core.RemotePlay(s); }
    else if (Is(c, "sens"))  { ok = Int(&i) && Int(&a) && i >= 0 && i <= MOD_COUNT && Setup::SensOk(a); if (ok) core.RemoteSens(i, a); setup_due_ = true; }
    else if (Is(c, "setup")) {
      ok = Int(&a) && Int(&b) && Int(&d) && Int(&i) && a >= 0 && b >= 0 && d >= 0 && i >= 0 && a < MOD_COUNT && b < MOD_COUNT && d < MOD_COUNT && i < INST_COUNT;
      const uint8_t mod[kSlots] = {(uint8_t)a, (uint8_t)b, (uint8_t)d};
      ok = ok && core.RemoteSetup(mod, (uint8_t)i);
      setup_due_ = true;
    }
    else if (Is(c, "meter")) { ok = Int(&i); meter_ = ok && i == 1; peak_ = -1.f; }
    else if (Is(c, "rbegin")) { ok = true; restoring_ = true; restored_ = 0; new (staging_) Image(); }
    else if (Is(c, "rsetup")) { ok = restoring_ && Bytes(&staging_->setup, sizeof(Setup)); }
    else if (Is(c, "rsound")) {
      Sound s;
      ok = restoring_ && Int(&i) && i >= 0 && i < kSounds && Bytes(&s, sizeof(s)) && HarnessCore::SoundOk(s);
      if (ok) {
        SoundBank& k = staging_->bank[i / ((1 + kPresets) * kSlots)][(i / (1 + kPresets)) % kSlots];
        (i % (1 + kPresets) ? k.preset[i % (1 + kPresets) - 1] : k.cur) = s;
        restored_++;
      }
    }
    else if (Is(c, "rend"))  { ok = restoring_ && Int(&i) && i == restored_ && core.RemoteReplace(*staging_); restoring_ = false; if (ok) SendAll(); }
    else if (Is(c, "restart")) { ok = true; act = kRestart; }
    else if (Is(c, "update"))  { ok = true; act = kUpdate; }
    ack_ = n;
    if (!ok) { snprintf(refused_, sizeof(refused_), "%u %.12s", (unsigned)n, c); play_due_ = true; }
    return act;
  }

  const char* version_ = "", *git_ = "";
  Image*      staging_ = nullptr;

  uint8_t           ring_[L_RX_RING];
  volatile uint32_t head_ = 0, tail_ = 0;
  volatile bool     lost_ = false;
  char  line_[L_LINE];
  char* at_ = line_;
  int   len_ = 0;
  bool  skip_ = false;

  char  tx_[2][L_TX];                      // the USB stack may still be sending the other one
  int   cur_ = 0;
  char* out_ = tx_[0];
  int   used_ = 0;

  bool     active_ = false, query_ = false, asked_ = false;
  bool     id_due_ = false, setup_due_ = false, play_due_ = false, sound_due_[kSounds] = {};
  int      next_sound_ = 0;
  uint32_t ack_ = 0, told_ack_ = 0;
  Sound    told_;
  int      told_slot_ = -1, told_loaded_ = -1;
  bool     told_changed_ = false;
  uint32_t play_ms_ = 0, meter_ms_ = 0, fail_ms_ = 0;
  bool     meter_ = false;
  float    peak_ = -1.f;
  bool     restoring_ = false;
  int      restored_ = 0;
  char     refused_[28] = {};
};
