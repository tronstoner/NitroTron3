// Unified pedal: all six modules in one firmware (docs/UNIFIED_PEDAL_PLAN.md).
//
// Which module sits on SW3 UP / MIDDLE / DOWN, bass / guitar, sensitivity and all
// sounds are stored in flash (harness.h) and read at start. A changed setup waits
// for the next start; nothing restarts the pedal by itself.
//
// The editor (app/) talks to it over USB: link.h. For tests a build can force the
// modules and the instrument (the stored setup is left alone):
//   make PEDAL=unified [SLOTS=vestige,armitage,sprawl] [INSTRUMENT=bass|guitar]
//
// The shell owns SW3, the K6 dry/wet mix (modules that do not own their
// output), the one bypass state of the pedal (FS2 for modules without their own),
// presets and the both-footswitch gestures (preset mode, bootloader).
//
// PROBE=1 adds a serial line every 2 s: CPU load per slot and free stack. The
// modules themselves compile exactly as without it (unlike DIAG=1).

#include "prelude.h"
#include <type_traits>
#include "slots.h"
#include "harness.h"
#include "link.h"
#include "unified_version.h"   // written by the Makefile

#ifdef UNIFIED_PROBE
#define CT3_DIAG_BUILD          // diag_link only, in this file only
#include "diag_link.h"          // src/core/io
static constexpr bool kProbe = true;
#else
static constexpr bool kProbe = false;
#endif

using clevelandmusicco::Hothouse;
using namespace daisy;


static constexpr int      kBlockSize        = 48;
static constexpr float    kMixSmooth        = 0.002f;   // as CT3_MIX_SMOOTH / NT3M_MIX_SMOOTH
static constexpr uint32_t kBootloaderHoldMs = 2000;
static constexpr bool     kCpuBoost         = true;     // 480 MHz on silicon revision V

// What the modules (and the K6 mix) read: the playing sound instead of the knob
// positions, and footswitch edges H_FS_PAIR_MS late.
class HarnessLayer : public ControlSurface {
 public:
  HarnessCore core;

  void Tick(uint32_t tick_ms) {               // replaces ControlSurface::Tick()
    ControlSurface::Tick(tick_ms);
    HarnessCore::Input in;
    in.now = System::GetNow();
    for (int i = 0; i < 6; i++) in.knob[i] = ControlSurface::Knob(i);
    for (int i = 0; i < 3; i++) in.sw[i]   = ControlSurface::Switch(i);
    for (int i = 0; i < 2; i++) in.fs[i]   = ControlSurface::Foot(i);
    in.boot_held = BothHeld(kBootloaderHoldMs);
    core.Tick(in);
  }
  // The raw footswitches, whatever the skew between the two presses.
  bool BootloaderHold() const { return BothHeld(kBootloaderHoldMs) && !core.Open(); }

  float Knob(int i) const override {
    return (!core.Ready() || core.Live(i)) ? ControlSurface::Knob(i) : core.Stored(i);
  }
  int Switch(int s) const override {
    if (!core.Ready()) return ControlSurface::Switch(s);
    return s == 0 ? core.Playing().sw1 : s == 1 ? core.Playing().sw2 : core.Slot();
  }
  // Modules that do not use the footswitches themselves never see them (own_feet):
  // what a module does with them on another pedal (NitroLab) has no place here.
  bool own_feet = false;
  const FootswitchEvent& Foot(int f) const override { return own_feet ? core.Foot(f) : idle_; }

 private:
  FootswitchEvent idle_;
};

Hothouse       hw;
HarnessLayer   cs;
Led            led1, led2;

alignas(kArenaAlign) static uint8_t g_arena[kArenaBytes];   // .bss = DTCM
static SlotSet      slots;
static volatile int g_active = 0;
static volatile bool g_bypass = false;   // shell bypass (modules without their own)
static bool g_off = false;                // the pedal's one bypass state, all modules. Starts on

// The stored setup and sounds in QSPI flash. Main loop only: an erase takes tens
// of ms up to a few hundred; audio keeps running (interrupt, code in SRAM).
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
static QspiPort               qspi_port;
static HarnessStore<QspiPort> store(qspi_port);

static HarnessLink g_link;
// Room for a backup while it arrives. SDRAM, so uninitialised: link.h constructs it.
alignas(Image) static uint8_t DSY_SDRAM_BSS g_staging[sizeof(Image)];
static void OnUsbReceive(uint8_t* d, uint32_t* n) { g_link.OnReceive(d, *n); }

static float wet_buf[kBlockSize], pre_buf[kBlockSize];
static float mix_smoothed = 0.f, dry_bypass = 0.f;
static bool  was_clean = false;           // audio thread: the last block was the shell bypass

// ---- Probe ------------------------------------------------------------------
static CpuLoadMeter g_cpu;
static uint32_t     g_init_ms = 0;
#ifdef UNIFIED_PROBE
extern "C" uint32_t _edtcmram_bss, _estack;   // the stack grows down between these
static constexpr uint32_t kPaint = 0xC5C5C5C5u;
__attribute__((noinline)) static void PaintStack() {
  const uintptr_t top = (uintptr_t)__get_MSP() - 256;
  for (volatile uint32_t* p = &_edtcmram_bss; (uintptr_t)p < top; p++) *p = kPaint;
}
static uint32_t StackNeverUsed() {
  const volatile uint32_t* p = &_edtcmram_bss;
  while (p < &_estack && *p == kPaint) p++;
  return (uint32_t)((uintptr_t)p - (uintptr_t)&_edtcmram_bss);
}
static void Report() {
  // diag_link gives up when nobody reads (also before the first connection) and
  // only starts again on `?`, which link.h receives here.
  if (g_link.TakeAsked()) { diag_link::St().dead = diag_link::St().failing = false; }
  static uint32_t last = 0;
  const uint32_t now = System::GetNow();
  if (now - last < 2000) return;
  last = now;
  const unsigned mx = (unsigned)(g_cpu.GetMaxCpuLoad() * 1000.f + 0.5f);
  const unsigned av = (unsigned)(g_cpu.GetAvgCpuLoad() * 1000.f + 0.5f);
  g_cpu.Reset();
  diag_link::PrintLine("UNI HB t=%u slot=%d %s cpu_max=%u cpu_avg=%u stack_free=%u/%u arena=%u/%u init=%ums mhz=%u",
      (unsigned)now, g_active, slots.info[g_active]->name, mx, av, (unsigned)StackNeverUsed(),
      (unsigned)((uintptr_t)&_estack - (uintptr_t)&_edtcmram_bss), (unsigned)slots.used, (unsigned)kArenaBytes,
      (unsigned)g_init_ms, (unsigned)(SystemCoreClock / 1000000u));
}
#else
static void PaintStack() {}
static void Report() {}
#endif

// ---- Audio --------------------------------------------------------------------
static void AudioCallback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t size) {
  if (kProbe) g_cpu.OnBlockStart();
  __set_FPSCR(__get_FPSCR() | (1UL << 24));   // flush denormals to zero in the audio interrupt
  hw.ProcessAllControls();

  if (g_bypass) {                             // shell bypass: the clean signal, no module runs
    for (size_t i = 0; i < size; i++) out[0][i] = out[1][i] = in[0][i];
    was_clean = true;
    if (kProbe) g_cpu.OnBlockEnd();
    return;
  }

  Module* m = slots.mod[g_active];
  for (size_t i = 0; i < size; i++) pre_buf[i] = in[0][i];
  m->PreProcess(pre_buf, size);
  m->Process(pre_buf, wet_buf, size);

  if (m->OwnsOutput()) {
    for (size_t i = 0; i < size; i++) out[0][i] = out[1][i] = wet_buf[i];
  } else {
    const float mix_target = MixCurve(RemapKnob(cs.Knob(5)));   // K6, equal power
    const float byp_target = m->Bypassed() ? 1.f : 0.f;
    if (was_clean) dry_bypass = byp_target;   // from the clean signal into a bypassed module: no dip in the dry
    for (size_t i = 0; i < size; i++) {
      mix_smoothed += (mix_target - mix_smoothed) * kMixSmooth;
      dry_bypass   += (byp_target - dry_bypass) * kMixSmooth;
      const float wg = sqrtf(mix_smoothed);
      float dg = sqrtf(1.f - mix_smoothed);
      dg += (1.f - dg) * dry_bypass;
      out[0][i] = out[1][i] = pre_buf[i] * dg + wet_buf[i] * wg;
    }
  }
  was_clean = false;
  if (kProbe) g_cpu.OnBlockEnd();
}

// "a,b,c" -> module ids; an unknown name leaves the stored module on that slot.
[[maybe_unused]] static void ParseSlots(const char* s, uint8_t (&ids)[kSlots]) {
  for (int slot = 0; slot < kSlots && *s; slot++) {
    const size_t n = strcspn(s, ",");
    for (int m = 0; m < MOD_COUNT; m++) {
      const char* name = kModules[m][INST_BASS]->name;
      if (strlen(name) == n && !strncmp(s, name, n)) ids[slot] = (uint8_t)m;
    }
    s += n;
    if (*s == ',') s++;
  }
}

// Only ever on the player's command (link.h). The bootloader starts the same
// firmware again, without its waiting time.
static void Restart() {
  hw.StopAdc();
  hw.StopAudio();
  System::Delay(50);
  System::ResetToBootloader(System::BootloaderMode::DAISY_SKIP_TIMEOUT);
}

static void EnterBootloader() {
  hw.StopAdc();
  hw.StopAudio();
  for (int i = 0; i < 16; i++) {
    led1.Set(i & 1 ? 0.f : 1.f); led2.Set(i & 1 ? 1.f : 0.f);
    led1.Update(); led2.Update();
    System::Delay(75);
  }
  System::ResetToBootloader(System::BootloaderMode::DAISY_INFINITE_TIMEOUT);
}

int main() {
  PaintStack();
  hw.Init(kCpuBoost && HAL_GetREVID() == REV_ID_V);
  hw.seed.StartLog(false);
  g_link.Init(UNIFIED_VERSION, UNIFIED_GIT, reinterpret_cast<Image*>(g_staging));
  hw.seed.usb_handle.SetReceiveCallback(OnUsbReceive, UsbHandle::FS_INTERNAL);
  __set_FPSCR(__get_FPSCR() | (1UL << 24));
  hw.SetAudioBlockSize(kBlockSize);
  hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);
  const float sr = hw.AudioSampleRate();
  if (kProbe) g_cpu.Init(sr, kBlockSize);

  cs.Init(hw);
  led1.Init(hw.seed.GetPin(Hothouse::LED_1), false);
  led2.Init(hw.seed.GetPin(Hothouse::LED_2), false);

  // The stored setup; none or damaged: Bordun / Sprawl / Schism, bass. The first
  // time also ChronoTron3's sounds, if there are any.
  uint8_t run[kSlots], inst;
  {
    static_assert(sizeof(Image) <= sizeof(g_arena), "");
    Image& img = *new (g_arena) Image();       // 2 KB: borrowed from the arena, still free now
    if (!store.Load(img) && TakeOverChronoTron3(qspi_port, img)) store.Write(img);
    memcpy(run, img.setup.mod, sizeof(run));
    inst = img.setup.inst;
#ifdef UNIFIED_SLOTS
    ParseSlots(UNIFIED_SLOTS, run);
#endif
#ifdef UNIFIED_INST
    inst = UNIFIED_INST;
#endif
    cs.core.Begin(img, run, inst);
    memset(g_arena, 0, sizeof(Image));         // modules start in zeroed memory
  }
  ModuleId ids[kSlots];
  for (int s = 0; s < kSlots; s++) ids[s] = (ModuleId)run[s];
  const uint32_t t0 = System::GetNow();
  if (!slots.Create(ids, (Instrument)inst, g_arena, sizeof(g_arena), sr)) EnterBootloader();
  for (int s = 0; s < kSlots; s++) slots.mod[s]->SetDetect(cs.core.Detect(run[s]));
  g_init_ms = System::GetNow() - t0;

  g_active = cs.Switch(2);
  slots.mod[g_active]->Activate();

  hw.StartAdc();
  hw.StartAudio(AudioCallback);

  while (true) {
    hw.DelayMs(10);
    const HarnessLink::Action action = g_link.Poll(cs.core);
    cs.Tick(10);

    if (!cs.core.Ready()) continue;            // the first ticks: ADC and switch debounce settle

    // The slot (SW3 or the editor). The entering module reads the controls before
    // the audio uses it. Two slots with the same module: one engine, it plays on.
    const int next = cs.core.Slot();
    Module* m = slots.mod[next];
    if (next != g_active && m != slots.mod[g_active]) {
      slots.mod[g_active]->Deactivate();
      m->Activate();
    }
    m->SetDetect(cs.core.Detect(run[next]));
    if (cs.core.TakeRestore()) m->RestoreExtras(cs.core.Playing().x, cs.core.Playing().knobs);
    // Bordun, Schism, Armitage: footswitches and LEDs are the shell's.
    const bool own = slots.info[next]->own_bypass;
    cs.own_feet = own;
    m->SetBypass(g_off);                       // bypassed / on stays so across modules
    m->Controls(cs, led1, led2);
    if (own) {
      g_off = m->Bypassed();                   // its FS2 may have changed it
    } else {
      if (cs.core.Foot(1).rising) g_off = !g_off;
      g_bypass = g_off;                        // before g_active: the entering module never runs while off
      led1.Set(0.f);
      led2.Set(g_off ? 0.f : 1.f);
    }
    g_active = next;
    if (own) g_bypass = false;                 // after g_active: it bypasses itself (trails)
    if (slots.shared_update) slots.shared_update();
    cs.core.AfterControls(System::GetNow(), m->ReadExtras());
    float a, b;                                // preset mode / confirmation over the module's LEDs
    if (cs.core.Leds(System::GetNow(), &a, &b)) { led1.Set(a); led2.Set(b); }
    led1.Update();
    led2.Update();
    if (action != HarnessLink::kNone) cs.core.RequestWrite();
    if (cs.core.TakeWrite()) store.Write(cs.core.GetImage());
    g_link.Send(cs.core, g_bypass ? -1.f : m->DetectLevel(), System::GetNow(), [](uint8_t* d, size_t n) {
      return hw.seed.usb_handle.TransmitInternal(d, n) == UsbHandle::Result::OK;
    });
    if (action == HarnessLink::kRestart) Restart();
    if (action == HarnessLink::kUpdate) EnterBootloader();

    Report();
    if (cs.BootloaderHold()) EnterBootloader();
  }
}
