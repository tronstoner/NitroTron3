// Unified pedal: all six modules in one firmware (docs/UNIFIED_PEDAL_PLAN.md).
//
// STEP 1, FIT PROOF: the three slots are fixed at build time
// (`make PEDAL=unified SLOTS=vestige,armitage,sprawl`), SW3 UP / MIDDLE / DOWN.
// Not here yet: presets, stored setup, bass / guitar choice (always bass).
//
// The shell owns SW3, the K6 dry/wet mix (modules that do not own their
// output), FS2 bypass for modules without their own, and the bootloader gesture.
//
// PROBE=1 adds a serial line every 2 s: CPU load per slot and free stack. The
// modules themselves compile exactly as without it (unlike DIAG=1).

#include "prelude.h"
#include "slots.h"

#ifdef UNIFIED_PROBE
#define CT3_DIAG_BUILD          // diag_link only, in this file only
#include "diag_link.h"          // src/core/io
static constexpr bool kProbe = true;
#else
static constexpr bool kProbe = false;
#endif

using clevelandmusicco::Hothouse;
using namespace daisy;

#ifndef UNIFIED_SLOTS
#define UNIFIED_SLOTS "vestige,armitage,sprawl"
#endif

static constexpr int      kBlockSize        = 48;
static constexpr float    kMixSmooth        = 0.002f;   // as CT3_MIX_SMOOTH / NT3M_MIX_SMOOTH
static constexpr uint32_t kBootloaderHoldMs = 2000;
static constexpr bool     kCpuBoost         = true;     // 480 MHz on silicon revision V

Hothouse       hw;
ControlSurface cs;
Led            led1, led2;

alignas(kArenaAlign) static uint8_t g_arena[kArenaBytes];   // .bss = DTCM
static SlotSet      slots;
static volatile int g_active = 0;
static volatile bool g_bypass = false;   // shell bypass (modules without their own)

static float wet_buf[kBlockSize], pre_buf[kBlockSize];
static float mix_smoothed = 0.f, dry_bypass = 0.f;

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
    for (size_t i = 0; i < size; i++) {
      mix_smoothed += (mix_target - mix_smoothed) * kMixSmooth;
      dry_bypass   += (byp_target - dry_bypass) * kMixSmooth;
      const float wg = sqrtf(mix_smoothed);
      float dg = sqrtf(1.f - mix_smoothed);
      dg += (1.f - dg) * dry_bypass;
      out[0][i] = out[1][i] = pre_buf[i] * dg + wet_buf[i] * wg;
    }
  }
  if (kProbe) g_cpu.OnBlockEnd();
}

// "a,b,c" -> module ids; an unknown name leaves the default on that slot.
static void ParseSlots(const char* s, ModuleId (&ids)[kSlots]) {
  for (int slot = 0; slot < kSlots && *s; slot++) {
    const size_t n = strcspn(s, ",");
    for (int m = 0; m < MOD_COUNT; m++) {
      const char* name = kModules[m][INST_BASS]->name;
      if (strlen(name) == n && !strncmp(s, name, n)) ids[slot] = (ModuleId)m;
    }
    s += n;
    if (*s == ',') s++;
  }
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
#ifdef UNIFIED_PROBE
  DIAG_LINK_INIT();
#endif
  __set_FPSCR(__get_FPSCR() | (1UL << 24));
  hw.SetAudioBlockSize(kBlockSize);
  hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);
  const float sr = hw.AudioSampleRate();
  if (kProbe) g_cpu.Init(sr, kBlockSize);

  cs.Init(hw);
  led1.Init(hw.seed.GetPin(Hothouse::LED_1), false);
  led2.Init(hw.seed.GetPin(Hothouse::LED_2), false);

  ModuleId ids[kSlots] = { MOD_BORDUN, MOD_SPRAWL, MOD_SCHISM };
  ParseSlots(UNIFIED_SLOTS, ids);
  const uint32_t t0 = System::GetNow();
  if (!slots.Create(ids, INST_BASS, g_arena, sizeof(g_arena), sr)) EnterBootloader();
  g_init_ms = System::GetNow() - t0;

  g_active = cs.Switch(2);
  slots.mod[g_active]->Activate();
  slots.mod[g_active]->Controls(cs, led1, led2);

  hw.StartAdc();
  hw.StartAudio(AudioCallback);

  while (true) {
    hw.DelayMs(10);
    cs.Tick(10);

    // SW3. The entering module reads the controls before the audio uses it.
    const int next = cs.Switch(2);
    Module* m = slots.mod[next];
    if (next != g_active && m != slots.mod[g_active]) {
      slots.mod[g_active]->Deactivate();
      m->Activate();
    }
    m->Controls(cs, led1, led2);
    g_active = next;
    if (slots.shared_update) slots.shared_update();

    if (slots.info[next]->own_bypass) {
      g_bypass = false;
    } else {
      if (cs.Foot(1).rising) g_bypass = !g_bypass;
      led2.Set(g_bypass ? 0.f : 1.f);
    }
    led1.Update();
    led2.Update();

    Report();
#ifdef UNIFIED_PROBE
    DIAG_LINK_POLL(hw.seed, "unified");
#endif
    if (cs.BothHeld(kBootloaderHoldMs)) EnterBootloader();
  }
}
