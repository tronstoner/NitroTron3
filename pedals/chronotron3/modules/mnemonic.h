#pragma once
//
// mnemonic — tap-tempo tape/BBD delay.  SW3 MIDDLE.
// Spec: docs/ChronoTron3/mnemonic-concept.md + mnemonic-impl-plan.md
//
// Analog-style delay: changing the delay time (knob, tap, or tape gesture) glides
// the read tap, so the pitch bends while it moves (varispeed) — never a
// clean-digital crossfade. Colour (K1/K3 filter + tape drive + K4 degrade) sits
// INSIDE the feedback loop, so repeats progressively age. K5 feedback runs into
// the always-on tape saturation up to a bounded self-oscillation (no ducker).
// On top: a Hazarai-style hold/loop, and FS1-hold tape gestures (spin-up /
// slow-down).
//
//   K1 = tone tilt / center — bipolar: CCW toward LPF · noon flat · CW toward HPF;
//        also narrows the band (0 at noon, rising toward both ends)
//   K2 = tap division (SW2 UP + DOWN) / Edge division (SW2 MID)
//   K3 = SW2 DOWN: PLL mode, 7 stepped zones (CCW /4 /2 PC2 normal x2 x3 x1.5 CW)
//        · UP/MID: unused
//   K4 = degrade — bipolar: CCW BBD/decimate · noon clean · CW tape warble/drive
//   K5 = bipolar: CCW reverb (blend + decay sweep + capped feedback) · noon off
//        · CW feedback (0 -> self-oscillation)
//   K6 = dry/wet mix (shell-owned equal-power; mnemonic does NOT own output)
//   SW1 = FS1-hold gesture: UP spin-up · MID loop record/play · DOWN slow-down
//   SW2 = UP tap divisions (one line) · MID Edge (two lines) · DOWN PLL (one line,
//         a gated CD4046-style PLL square is written into the delay instead of the input)
//   FS1 = tap tempo (tap) / SW1 gesture (hold) — unified hold-then-commit
//   FS2 = bypass (tap: gate send, trail rings) / kill+clear (hold)
//   LED1 = delay-clock blink · LED2 = bypass / loop state
//
// Requires daisy.h + hothouse.h + control_surface.h + knob_map.h included first.
//
#include "module.h"
#include "mnemonic_constants.h"
#include "mnemonic_degrade.h"   // K4 bipolar BBD/Tape degradation engine
#include "ring_buffer.h"   // core/blocks — mono circular buffer with ReadFrac
#include "grain_voice.h"   // core/blocks — grain player for the freeze voice
#include "mnemonic_multiband_freeze.h"   // multiband incommensurate granular freeze (SW1 DOWN)
#include "constants.h"          // pedals/chronotron3 — CT3_BLOCK_SIZE
#include "clouds_reverb_48k.h"  // core/blocks — K5-CCW reverb (shared with sprawl)
#include "env_follower.h"       // core/blocks — MoogerFooger follower (PLL dynamics)
#include "pll.h"                // core/blocks — CD4046-style PLL (SW2 DOWN)
#include "phaser.h"             // core/blocks — Schism phaser (K3 pre-effect, SW2 UP CCW)
#include "flanger.h"            // core/blocks — flanger (K3 pre-effect, SW2 UP CW)
#include "freq_shifter.h"       // core/blocks — Bode shifter (K3, SW2 MID telephone line)
#include <math.h>
#include <cstring>         // memset (kill)

// ---------------------------------------------------------------------------
// SDRAM storage — delay line + loop capture. File scope (single TU) is safe.
// ---------------------------------------------------------------------------
static float DSY_SDRAM_BSS mnem_delay_slab[MNEM_DELAY_SAMPLES];
// Second delay line — the Edge quarter (support) line (SW2 MID only; idle
// otherwise). Independent feedback loop so the two Edge rhythms don't smear.
static float DSY_SDRAM_BSS mnem_delay2_slab[MNEM_DELAY_SAMPLES];
// Two loop slabs: one plays, one records (scratch). Commit = pointer swap, so a
// short tap that recorded into scratch never disturbs the loop already playing.
static float DSY_SDRAM_BSS mnem_loop_slab_a[MNEM_LOOP_SAMPLES];
static float DSY_SDRAM_BSS mnem_loop_slab_b[MNEM_LOOP_SAMPLES];
// Two freeze slabs: one grain-plays, one captures (circular). Commit = pointer
// swap, so a re-freeze captures cleanly while the current freeze keeps playing.
static float DSY_SDRAM_BSS mnem_freeze_slab_a[MNEM_FREEZE_SAMPLES];
static float DSY_SDRAM_BSS mnem_freeze_slab_b[MNEM_FREEZE_SAMPLES];
// Multiband freeze: 3 SDRAM band buffers + a chronological extract of the capture.
static float DSY_SDRAM_BSS mnem_mb_low[MNEM_FREEZE_SAMPLES];
static float DSY_SDRAM_BSS mnem_mb_mid[MNEM_FREEZE_SAMPLES];
static float DSY_SDRAM_BSS mnem_mb_high[MNEM_FREEZE_SAMPLES];
static float DSY_SDRAM_BSS mnem_freeze_chrono[MNEM_FREEZE_SAMPLES];
// K5-CCW reverb: Clouds FDN storage (12-bit companded uint16_t).
static uint16_t DSY_SDRAM_BSS mnem_reverb_slab[16384];

static inline float MnemClamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

// One-pole low-pass (tape HF loss, BBD rounding).
struct MnemOnePole {
  float z = 0.f, a = 0.f;
  void SetLP(float fc, float sr) { a = expf(-2.f * 3.14159265f * fc / sr); }
  float LP(float in) { z = in * (1.f - a) + z * a; return z; }
  void Reset() { z = 0.f; }
};

// Cytomic TPT state-variable filter — one core yields LP / BP / HP at once.
struct MnemSVF {
  float ic1 = 0.f, ic2 = 0.f, a1 = 0.f, a2 = 0.f, a3 = 0.f, k = 0.f;
  void Set(float fc, float Q, float sr) {
    float g = tanf(3.14159265f * fc / sr);
    k = 1.f / Q;
    a1 = 1.f / (1.f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
  }
  void CopyCoefFrom(const MnemSVF& o) { a1 = o.a1; a2 = o.a2; a3 = o.a3; k = o.k; }
  void Process(float x, float& lp, float& bp, float& hp) {
    float v3 = x - ic2;
    float v1 = a1 * ic1 + a2 * v3;
    float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.f * v1 - ic1;
    ic2 = 2.f * v2 - ic2;
    lp = v2; bp = v1; hp = x - k * v1 - v2;
  }
  void Reset() { ic1 = ic2 = 0.f; }
};


class Mnemonic : public Module {
 public:
  // -------------------------------------------------------------------------
  void Init(float sr) override {
    sr_ = sr;
    delay_.Init(mnem_delay_slab, MNEM_DELAY_SAMPLES);
    delay2_.Init(mnem_delay2_slab, MNEM_DELAY_SAMPLES);
    memset(mnem_delay2_slab, 0, MNEM_DELAY_SAMPLES * sizeof(float));
    loop_play_buf_ = mnem_loop_slab_a;
    loop_rec_buf_  = mnem_loop_slab_b;
    memset(mnem_loop_slab_a, 0, MNEM_LOOP_SAMPLES * sizeof(float));
    memset(mnem_loop_slab_b, 0, MNEM_LOOP_SAMPLES * sizeof(float));
    freeze_play_.Init(mnem_freeze_slab_a, MNEM_FREEZE_SAMPLES);
    freeze_cap_.Init(mnem_freeze_slab_b, MNEM_FREEZE_SAMPLES);
    memset(mnem_freeze_slab_a, 0, MNEM_FREEZE_SAMPLES * sizeof(float));
    memset(mnem_freeze_slab_b, 0, MNEM_FREEZE_SAMPLES * sizeof(float));

    base_delay_ = 0.001f * 400.f * sr_;   // 400 ms default
    base_delay_sm_ = base_delay_;
    target_eff_ = base_delay_;
    read_delay_ = base_delay_;

    gest_atk_coef_ = 1.f - expf(-1.f / (MNEM_GEST_ATK_MS * 0.001f * sr_));
    gest_rel_coef_ = 1.f - expf(-1.f / (MNEM_GEST_REL_MS * 0.001f * sr_));
    send_coef_ = 1.f - expf(-1.f / (0.003f * sr_));            // 3 ms send gate ramp
    panic_rise_coef_ = 1.f - expf(-1.f / (MNEM_PANIC_RISE_MS * 0.001f * sr_));  // re-engage ramp
    panic_fall_coef_ = 1.f - expf(-1.f / (MNEM_PANIC_FADE_MS * 0.001f * sr_));  // panic spin-down
    ngate_env_atk_ = 1.f - expf(-1.f / (MNEM_NGATE_ENV_ATK_MS * 0.001f * sr_));
    ngate_env_rel_ = 1.f - expf(-1.f / (MNEM_NGATE_ENV_REL_MS * 0.001f * sr_));
    ngate_open_    = 1.f - expf(-1.f / (MNEM_NGATE_OPEN_MS    * 0.001f * sr_));
    ngate_close_   = 1.f - expf(-1.f / (MNEM_NGATE_CLOSE_MS   * 0.001f * sr_));
    param_smooth_ = 1.f - expf(-1.f / (MNEM_SMOOTH_MS * 0.001f * sr_));  // feedback/EQ/degrade zipper smoother
    time_smooth_  = 1.f - expf(-1.f / (MNEM_TIME_SMOOTH_MS * 0.001f * sr_));  // K2 delay-time de-jitter
    fb_env_coef_ = 1.f - expf(-1.f / (MNEM_FB_CTL_MS * 0.001f * sr_));
    fb_duck_atk_ = 1.f - expf(-1.f / (MNEM_FB_DUCK_ATK_MS * 0.001f * sr_));
    fb_duck_rel_ = 1.f - expf(-1.f / (MNEM_FB_DUCK_REL_MS * 0.001f * sr_));
    loop_fade_coef_ = 1.f - expf(-1.f / (MNEM_LOOP_FADE_MS * 0.001f * sr_));
    loop_xfade_samps_ = (size_t)(MNEM_LOOP_XFADE_MS * 0.001f * sr_);
    freeze_amp_coef_ = 1.f - expf(-1.f / (MNEM_FREEZE_AMP_MS * 0.001f * sr_));
    multiband_freeze_.Init(sr_, mnem_mb_low, mnem_mb_mid, mnem_mb_high, (int)MNEM_FREEZE_SAMPLES);
    multiband_freeze_.SetXovers(MNEM_MB_XLO, MNEM_MB_XHI);
    multiband_freeze_.SetLoopLens(MNEM_MB_LOOP_LO, MNEM_MB_LOOP_MID, MNEM_MB_LOOP_HI);
    multiband_freeze_.SetGrain(0, MNEM_MB_GLEN_LO,  MNEM_MB_OVERLAP, MNEM_MB_SPRAY_LO);
    multiband_freeze_.SetGrain(1, MNEM_MB_GLEN_MID, MNEM_MB_OVERLAP, MNEM_MB_SPRAY_MID);
    multiband_freeze_.SetGrain(2, MNEM_MB_GLEN_HI,  MNEM_MB_OVERLAP, MNEM_MB_SPRAY_HI);

    SetFilters(2000.f, 2000.f);   // harmless defaults until first Controls
    sec_hp_.Set(MNEM_SEC_HP_HZ, 0.707f, sr_);  sec_lp_.Set(MNEM_SEC_LP_HZ, 0.707f, sr_);
    reverb_.Init(mnem_reverb_slab, MNEM_RESAMPLER_CUTOFF_HZ, MNEM_RESAMPLER_PROTO_FS_HZ,
                 MNEM_REVERB_IN_GAIN, MNEM_REVERB_TIME_MIN, MNEM_REVERB_AMT_SMOOTH);
    pll_.Init(sr_, MNEM_PLL_VCO_MIN_HZ, MNEM_PLL_VCO_CENTRE_HZ, MNEM_PLL_VCO_MAX_HZ);
    pll_.SetLoopFilterHz(MNEM_PLL_LF_HZ);
    pll_envf_.Init(sr_);
    pll_.SetTriGain(MNEM_PLL_TRAP_GAIN);
    pll_.SetFrontEnd(MNEM_PLL_FRONT_END, MNEM_PLL_FE_HP_HZ, MNEM_PLL_FE_LP_HZ, MNEM_PLL_FE_LP_Q);
    pll_.SetOutputHighpass(MNEM_PLL_OUT_HP_HZ);              // the "triangle" zones play a trapezoid
    pll_gate_atk_ = 1.f - expf(-1.f / (MNEM_PLL_GATE_ATK_MS * 0.001f * sr_));
    pll_gate_rel_ = 1.f - expf(-1.f / (MNEM_PLL_GATE_REL_MS * 0.001f * sr_));
    degrade_.Init(sr_);
    phaser_.Init(sr_);
    tel_shift_.Init(sr_);
    flanger_.Init(sr_, MNEM_FLANGER_MIN_MS, MNEM_FLANGER_MAX_MS, MNEM_FLANGER_FB);
    phaser_.SetTriShape(MNEM_PRE_LFO_SYMMETRY, MNEM_PRE_LFO_CURVE);
    flanger_.SetShape(MNEM_FLANGER_LFO_SYMMETRY, MNEM_FLANGER_LFO_CURVE);
    flanger_.SetLogSweep(MNEM_FLANGER_LOG_SWEEP);
    pre_step_ = 1.f / (MNEM_PRE_XFADE_MS * 0.001f * sr_);
    pre_mix_coef_ = 1.f - expf(-1.f / (MNEM_PRE_XFADE_MS * 0.001f * sr_));
    // Sprawl's voicing of the shared engine (2026-10-08).
    degrade_.SetFoldScale(MNEM_DEG_BBD_FOLD_SCALE);
    degrade_.SetBbdLpfScale(MNEM_DEG_BBD_LPF_SCALE);
    degrade_.SetTapeDriveScale(MNEM_DEG_TAPE_DRIVE_SCALE);
    degrade_.SetTapeLevel(MNEM_DEG_TAPE_LEVEL);
    degrade_.SetBbdLevel(MNEM_DEG_BBD_LEVEL);
    degrade_.SetTapeDepthScale(MNEM_DEG_TAPE_DEPTH_SCALE);
    degrade_.SetBbdSlip(MNEM_DEG_BBD_SLIP);
    degrade_.SetBbdReplayMix(MNEM_DEG_BBD_REPLAY_MIX);
    degrade_.SetBbdCrush(MNEM_DEG_BBD_CRUSH);
    degrade_.SetBbdDrift(MNEM_DEG_BBD_DRIFT);
    degrade_.SetBbdDepthComp(MNEM_DEG_BBD_DEPTH_COMP);
    degrade_.SetTapeDepthComp(MNEM_DEG_TAPE_DEPTH_COMP);
  }

  void SetDetect(float t) override { detect_ = t; }
  float DetectLevel() const override { return pll_mode_ ? pll_env_ / (MNEM_PLL_GATE_THR * detect_) : -1.f; }
  void Activate() override {
    snap_ = true;                 // snap read tap to target on first Controls (no sweep-in)
    gesture_engaged_ = false; gest_amt_ = 0.f;
    freeze_capturing_ = false; freeze_playing_ = false; freeze_amp_ = 0.f;
    for (int g = 0; g < MNEM_FREEZE_GRAINS; g++) freeze_grains_[g].Reset();
    multiband_freeze_.Stop();
    hp1_.Reset(); hp2_.Reset(); lp1_.Reset(); lp2_.Reset();
    sec_hp_.Reset(); sec_lp_.Reset();
  }

  // Presets: the tapped quarter (ms) and the two stepped selectors with
  // hysteresis (K2 division, K3 shift step).
  ModuleExtras ReadExtras() const override {
    ModuleExtras x;
    x.tempo  = have_tempo_ ? quarter_ms_ : 0.f;
    x.sel[0] = (int16_t)div_idx_;
    x.sel[1] = (int16_t)tel_step_;
    return x;
  }
  void RestoreExtras(const ModuleExtras& x, const float* /*knobs*/) override {
    have_tempo_ = x.tempo > 0.f;
    if (have_tempo_) quarter_ms_ = x.tempo;
    div_idx_  = x.sel[0];
    tel_step_ = x.sel[1];
    last_tap_ms_ = 0; tap_wr_ = 0;
  }

  // -------------------------------------------------------------------------
  // Control-rate: knobs / switches / footswitches / LEDs.
  // -------------------------------------------------------------------------
  void Controls(const ControlSurface& cs,
                daisy::Led& led1, daisy::Led& led2) override {
    const uint32_t now = daisy::System::GetNow();
    sw1_ = cs.Switch(0);
    sw2_ = cs.Switch(1);
    // SW2 time mode: UP = tap divisions (one line) · MIDDLE = Edge (two
    // lines) · DOWN = PLL (one line, timed like UP). Knob-time is retired.
    pll_mode_ = (sw2_ == 2);
    edge_ = (sw2_ == 1);                             // "two delay lines"

    // Knob layout aligned across the three time-based modules (2026-09-14):
    // K2 = time/length, K4 = character/texture, K5 = feedback on both mnemonic
    // and sprawl (and K4 = texture on vestige too). Named by FUNCTION here so a
    // future re-map is one line each and the code below never lies about which
    // physical knob it reads. Hardware index in the comment.
    const float knob_tilt    = RemapKnob(cs.Knob(0));  // K1 (was K4)
    const float knob_time    = RemapKnob(cs.Knob(1));  // K2 (was K1)
    const float knob_k3      = RemapKnob(cs.Knob(2));  // K3: PLL mode (SW2 DOWN only)
    const float knob_degrade = RemapKnob(cs.Knob(3));  // K4 (was K3)
    const float knob_fb      = RemapKnob(cs.Knob(4));  // K5 (was K2)

    // ---- K5 bipolar: reverb (CCW) / feedback (CW) -------------------------
    // Same shape as sprawl's K5, mutually exclusive with a centre deadzone.
    // CCW opens the DECAY as it opens the blend, and ramps in a capped amount
    // of feedback so the wash has repeats underneath it instead of a single
    // repeat. Unlike sprawl, the two sides are therefore not exclusive.
    {
      const float k5c = knob_fb - 0.5f;                    // [-0.5, +0.5]
      const float span = 0.5f - MNEM_K5_DEADZONE;
      if (k5c > MNEM_K5_DEADZONE) {                        // CW = feedback
        fb_gain_     = ((k5c - MNEM_K5_DEADZONE) / span) * MNEM_FB_MAX;
        reverb_amt_  = 0.f;
      } else if (k5c < -MNEM_K5_DEADZONE) {                // CCW = reverb
        const float r = (-k5c - MNEM_K5_DEADZONE) / span;  // 0 at the edge, 1 full CCW
        // Taper per axis (MNEM_REVERB_*_CURVE): blend is curved so the wash
        // arrives early, decay is linear. 1.0 on either = linear.
        const float r_amt  = powf(r, MNEM_REVERB_AMT_CURVE);
        const float r_time = powf(r, MNEM_REVERB_TIME_CURVE);
        // Feedback under the wash MIRRORS the CW side exactly (same distance
        // from noon -> same gain), then CLAMPS at the top so this side cannot
        // self-oscillate. A clamp, deliberately — scaling the ramp instead
        // weakens every position, which is not what "cap the top end" means.
        fb_gain_     = r * MNEM_FB_MAX;
        if (fb_gain_ > MNEM_REVERB_FB_CEIL) fb_gain_ = MNEM_REVERB_FB_CEIL;
        // Capped: the blend is a crossfade, so a full-wet extreme would remove
        // the very repeats the feedback above is adding (see MNEM_REVERB_AMT_MAX).
        reverb_amt_  = r_amt * MNEM_REVERB_AMT_MAX;
        reverb_.SetTime(MNEM_REVERB_TIME_MIN +
                        r_time * (MNEM_REVERB_TIME_MAX - MNEM_REVERB_TIME_MIN));
      } else {                                             // deadzone = neither
        fb_gain_     = 0.f;
        reverb_amt_  = 0.f;
      }
    }

    // ---- K4 degrade: bipolar BBD (CCW) / Tape (CW) engine ----------------
    // Base tape warmth stays always-on (TapeDrive, constant); K4 drives the
    // degrade chains on top (clean-ish dead-zone at centre). Colour is applied in
    // the loop; the tape speed-irregularity modulates the MAIN read tap (Process).
    tape_drive_ = MNEM_TAPE_DRIVE;                  // constant base warmth
    float p3 = (knob_degrade - 0.5f) * 2.f;         // p in [-1,+1]
    degrade_.SetDepth(p3);                          // (dead-zone in engine)
    // Degrade output makeup (both K4 sides): the colour loses level as K4 goes
    // deeper. Compensate on the WET OUTPUT (post-loop — the feedback / rolloff /
    // ducking balance is NOT touched): MNEM_DEG_MAKEUP_DB over the K4 travel,
    // linearly interpolated. Volume only; no EQ.
    {
      const float kp = knob_degrade * (float)(MNEM_DEG_MAKEUP_N - 1);
      int ki = (int)kp; if (ki > MNEM_DEG_MAKEUP_N - 2) ki = MNEM_DEG_MAKEUP_N - 2;
      const float db = MNEM_DEG_MAKEUP_DB[ki] + (MNEM_DEG_MAKEUP_DB[ki + 1] - MNEM_DEG_MAKEUP_DB[ki]) * (kp - (float)ki);
      bbd_out_gain_ = powf(10.f, db / 20.f);
    }

    // ---- K1 tilt/center + narrow (converging 24 dB HP+LP), all SW2 modes --
    // Wide band edges from K1: CCW lowers the LP (dark), CW raises the HP
    // (thin), noon = 20 Hz .. 20 kHz. The narrow amount (formerly K3) now also
    // comes from K1: 0 at noon, rising toward both ends to MNEM_K1_NARROW_MAX;
    // it shrinks both edges toward the geometric center => a band-limit by
    // convergence, resonant at both cutoffs (no single peak).
    const float eq_tilt = knob_tilt;
    float tilt = (eq_tilt - 0.5f) * 2.f * MNEM_K1_RANGE;   // -RANGE .. +RANGE (full K1 = old ~9:00 / 15:00)
    const float eq_narrow = MNEM_K1_NARROW_MAX *
        powf(tilt < 0.f ? -tilt : tilt, MNEM_K1_NARROW_CURVE);

    // ---- K3 pre-effect (SW2 UP): CCW phaser · noon off · CW flanger ------
    {
      int kind = 0; float u = 0.f;
      if (sw2_ == 0 && !bypassed_) {
        // RAW K3 (no RemapKnob end zones): the full rotation is travel; the ends
        // need not be reached exactly (2026-10-11).
        float k3raw = cs.Knob(2);
        k3raw = k3raw < 0.f ? 0.f : (k3raw > 1.f ? 1.f : k3raw);
        const float c = k3raw - 0.5f, a = fabsf(c);
        if (a > MNEM_PRE_DEADZONE) { kind = (c < 0.f) ? 1 : 2; u = (a - MNEM_PRE_DEADZONE) / (0.5f - MNEM_PRE_DEADZONE); }
      }
      if (u > 1.f) u = 1.f;
      const float ub = (u < MNEM_PRE_RATE_TOP_KNEE) ? u : MNEM_PRE_RATE_TOP_KNEE;
      float rate = MNEM_PRE_RATE_MIN * powf(MNEM_PRE_RATE_MAX / MNEM_PRE_RATE_MIN, powf(ub, MNEM_PRE_RATE_CURVE));
      if (u > MNEM_PRE_RATE_TOP_KNEE)   // top section: on to TOP_HZ, exponential
        rate *= powf(MNEM_PRE_RATE_TOP_HZ / rate, (u - MNEM_PRE_RATE_TOP_KNEE) / (1.f - MNEM_PRE_RATE_TOP_KNEE));
      if (kind == 1) {   // the phaser maps its K3 magnitude over ITS range (PHASER_LFO_TRI_*): invert that
        float mag = logf(rate / PHASER_LFO_TRI_HZ_MIN) / logf(PHASER_LFO_TRI_HZ_MAX / PHASER_LFO_TRI_HZ_MIN);
        if (mag < 1e-4f) mag = 1e-4f;
        phaser_.SetParams(MNEM_PHASER_K1, MNEM_PHASER_K2, -mag);   // triangle
      }
      if (kind == 2) flanger_.SetRate(rate);
      pre_mix_tgt_ = (u < MNEM_PRE_FADE) ? u / MNEM_PRE_FADE : 1.f;      // fade-in over the first FADE
      pre_kind_tgt_ = kind;
    }

    // ---- K3 (SW2 MID): Bode frequency shift on the telephone line ---------
    if (edge_) {
      float k3raw = cs.Knob(2);
      k3raw = k3raw < 0.f ? 0.f : (k3raw > 1.f ? 1.f : k3raw);
      const float kn = (k3raw - 0.5f) * 2.f, ak = fabsf(kn);
      if (ak <= MNEM_TEL_SHIFT_DEADZONE) {
        tel_step_ = 0;
      } else {
        const float t   = (ak - MNEM_TEL_SHIFT_DEADZONE) / (1.f - MNEM_TEL_SHIFT_DEADZONE);   // 0..1
        const float pos = t * (float)MNEM_TEL_SHIFT_STEPS;                                   // 0..STEPS
        const int   sgn = (kn < 0.f) ? -1 : 1;
        int j = (int)ceilf(pos); if (j < 1) j = 1; if (j > MNEM_TEL_SHIFT_STEPS) j = MNEM_TEL_SHIFT_STEPS;
        // hysteresis: keep the current step while K3 stays within HYST of it
        const int cur = tel_step_ * sgn;   // > 0 when on the same side
        if (cur > 0 && fabsf(pos - ((float)cur - 0.5f)) < 0.5f + MNEM_TEL_SHIFT_HYST) j = cur;
        tel_step_ = sgn * j;
      }
      float hz = 0.f;
      if (tel_step_ != 0) {
        const int n = (tel_step_ > 0 ? tel_step_ : -tel_step_) - 1;   // 0 .. STEPS-1 semitones
        hz = MNEM_TEL_SHIFT_ROOT_HZ * exp2f((float)n / 12.f + (tel_step_ > 0 ? MNEM_TEL_SHIFT_UP_OCT : 0.f));
        if (tel_step_ > 0) hz = -hz;   // (as in sprawl: CCW = down, CW = up with this shifter's sign)
      }
      tel_shift_.SetShiftHz(hz);
    }

    // ---- K3: PLL mode selector (SW2 DOWN), 7 stepped zones, no blending ---
    {
      int z = (int)(knob_k3 * (float)MNEM_PLL_ZONES);
      if (z > MNEM_PLL_ZONES - 1) z = MNEM_PLL_ZONES - 1;
      pll_.SetMode(MNEM_PLL_FB_DIV[z], MNEM_PLL_OUT_DIV[z], MNEM_PLL_PC2[z], MNEM_PLL_TRI[z]);
      pll_.SetOutKind(MNEM_PLL_OUT_KIND[z]);
      pll_zone_ = z;                                     // (its loop filter: set per block with the dynamics)
      trem_k_ = MNEM_PLL_TREM[z];                         // 0 none, 2 straight, 3 triplet
    }

    // Curve |tilt| for more sensitivity around noon (see MNEM_FILT_TILT_CURVE).
    float tmag = powf(tilt < 0.f ? -tilt : tilt, MNEM_FILT_TILT_CURVE);
    float lo0 = MNEM_FILT_FMIN * powf(MNEM_FILT_HP_MAX / MNEM_FILT_FMIN,
                                      tilt > 0.f ? tmag : 0.f);
    float hi0 = MNEM_FILT_FMAX * powf(MNEM_FILT_LP_MIN / MNEM_FILT_FMAX,
                                      tilt < 0.f ? tmag : 0.f);
    float center = sqrtf(lo0 * hi0);
    lo_ = center * powf(lo0 / center, 1.f - eq_narrow);    // HP cutoff target (smoothed in Process)
    hi_ = center * powf(hi0 / center, 1.f - eq_narrow);    // LP cutoff target

    // Edge secondary telephone band: fixed mids that FOLLOW K1 only slightly
    // (~25%) — shifts with the main tone but never leaves the mids. Control-rate.
    float shift = powf(2.f, tilt * MNEM_SEC_FOLLOW_OCT);   // K4 tilt: +-0.5 oct
    float nar   = 1.f + eq_narrow * MNEM_SEC_FOLLOW_NAR;   // K1 narrow follows a touch
    sec_hp_.Set(MNEM_SEC_HP_HZ * shift * nar, 0.707f, sr_);
    sec_lp_.Set(MNEM_SEC_LP_HZ * shift / nar, 0.707f, sr_);

    // Narrow bands lose level at their CENTER through the cascade; in the loop
    // that reads as "silenced". Compensate with a center-gain makeup (rises as K5
    // narrows; auto-falls if RES_Q adds resonance, which lifts the center itself).
    // MNEM_FILT_MAKEUP_XS over-compensates (>1) so narrow K5 sits louder, not just
    // level-restored — only the above-unity part is scaled, so wide K5 stays flat.
    float r = (hi_ > lo_) ? hi_ / lo_ : 1.0001f;
    float xh = sqrtf(r), xl = 1.f / xh, Q = MNEM_FILTER_RES_Q;
    float hpM = (xh * xh) / sqrtf((1.f - xh * xh) * (1.f - xh * xh) + (xh / Q) * (xh / Q));
    float lpM = 1.f        / sqrtf((1.f - xl * xl) * (1.f - xl * xl) + (xl / Q) * (xl / Q));
    float cg = hpM * lpM; cg *= cg;                    // two cascaded stages each
    float comp = 1.f + (1.f / (cg + 1e-6f) - 1.f) * MNEM_FILT_MAKEUP_XS;
    filter_makeup_ = MnemClamp(comp, 1.f, MNEM_FILT_MAKEUP_MAX);

    // ---- K1 delay time / division, by SW2 --------------------------------
    // SW2 is all tap-derived now (knob-time retired): UP = divisions,
    // MIDDLE = Edge (+ companion line), DOWN = PLL (one line, same as UP).
    {
      int d = QuantizeDivision(knob_time);
      // Seed the quarter from the knob (via the retired knob-time curve) until
      // a tap is tracked, so there's a sensible tempo instead of a 0/stale
      // leading edge. 1:1 = quarter.
      float q_ms = have_tempo_ ? quarter_ms_ : KnobTimeMs(knob_time) * MNEM_TAP_INIT_RATIO;
      base_delay_ = q_ms * MNEM_DIV_RATIOS[d] * 0.001f * sr_;
      trem_delay_s_ = q_ms * MNEM_DIV_RATIOS[d] * 0.001f * sr_;      // PLL tremolo: the delay time (samples)
      if (edge_)                                       // + companion line
        base_delay2_ = q_ms * MNEM_EDGE_SECONDARY_RATIOS[d] * 0.001f * sr_;
    }
    base_delay_ = MnemClamp(base_delay_, 0.001f * MNEM_TIME_MIN_MS * sr_,
                            (float)MNEM_DELAY_SAMPLES - 2.f);
    base_delay2_ = MnemClamp(base_delay2_, 0.001f * MNEM_TIME_MIN_MS * sr_,
                             (float)MNEM_DELAY_SAMPLES - 2.f);
    degrade_.SetBbdSlipTimeRef(base_delay_ * 1000.f / sr_, MNEM_DEG_SLIP_SYNC);   // slips scale to the delay time
    if (snap_) {                                   // first Controls after Activate: no ramp-in
      read_delay_ = base_delay_; base_delay_sm_ = base_delay_;
      read_delay2_ = base_delay2_; base_delay2_sm_ = base_delay2_;
      lo_sm_ = lo_; hi_sm_ = hi_;
      fb_sm_ = fb_gain_; drive_sm_ = tape_drive_; makeup_sm_ = filter_makeup_;
      snap_ = false;
    }

    // ---- FS1: unified hold-then-commit -----------------------------------
    // Downpress is the universal event; press length disambiguates it:
    //   released < MNEM_TAP_RELEASE_MS  -> TAP (tempo / rhythm, per SW2)
    //   held    >= MNEM_LONGPRESS_MS    -> sustained gesture (SW1 latched at down):
    //                                      MID = loop record · UP/DOWN = tape
    //   released in the deadzone        -> no-op
    // In loop mode we always record into the scratch buffer from the downpress and
    // only commit (pointer-swap) once the press becomes a sustained gesture, so a
    // short tap never disturbs the loop already playing.
    const FootswitchEvent& f1 = cs.Foot(0);
    if (f1.rising) {
      f1_down_ms_ = f1.edge_ms;
      f1_mode_ = sw1_;                       // latch SW1 for the whole press
      f1_gesture_committed_ = false;
      loop_committed_this_press_ = false;
      clock_next_ms_ = now;                  // re-align the LED clock blink to this tap (fires now)
      trem_reset_ = true;                    // PLL tremolo: the tap is its downbeat
      if (f1_mode_ == 1) {                   // MID: start scratch recording now
        loop_scratch_recording_ = true;
        loop_rec_write_ = 0;
        loop_rec_full_ = false;
      } else if (f1_mode_ == 2) {            // DOWN: start freeze capture (circular)
        freeze_capturing_ = true;            // keeps only the last WIN_MS; commit on release
      }
    }
    if (f1.down && !f1_gesture_committed_ &&
        f1.held_ms >= MNEM_LONGPRESS_MS) {
      f1_gesture_committed_ = true;          // crossed into sustained-gesture land
      if (f1_mode_ == 0) { gesture_engaged_ = true; gest_dir_ = +1; }   // spin-up
      // f1_mode_ == 1 (loop): record confirmed -> duck the currently-playing loop
      // so the new take isn't recorded/heard against the old one. Commit on release.
      else if (f1_mode_ == 1 && loop_playing_) loop_gain_target_ = 0.f;
      // f1_mode_ == 2 (freeze): capture keeps running; commit on release.
    }
    if (loop_rec_full_) {                    // scratch hit the ceiling: auto record-end
      loop_rec_full_ = false;
      if (loop_scratch_recording_ && f1_gesture_committed_) {
        CommitLoopFromScratch();
        loop_committed_this_press_ = true;
      }
    }
    if (f1.falling) {
      uint32_t held = f1.edge_ms - f1_down_ms_;
      if (!loop_committed_this_press_) {
        if (f1_gesture_committed_) {
          if (f1_mode_ == 1) CommitLoopFromScratch();       // loop: commit + play
          else if (f1_mode_ == 2) CommitFreeze();           // freeze: swap + grain-loop
          // UP tape gesture ends via the gesture_engaged_ reset below.
        } else if (held < MNEM_TAP_RELEASE_MS) {
          RegisterTap(f1_down_ms_);   // TAP (downpress-timed). Unconditional now:
                                      // every SW2 position is tap-derived since
                                      // knob-time was retired.
        }
        // else: released in the deadzone -> no-op
      }
      loop_scratch_recording_ = false;       // discard any uncommitted scratch
      freeze_capturing_ = false;             // stop the circular capture
      f1_gesture_committed_ = false;
      loop_committed_this_press_ = false;
      gesture_engaged_ = false;              // release ends the tape gesture (slew back)
    }

    // ---- FS2: bypass (tap) / PANIC (hold) --------------------------------
    // Short tap  = normal bypass: the delay trail rings out naturally.
    // Long-press = panic escape: force bypass + kill loop + spin the feedback/
    //              tail down to true silence (always available, even at fb>=1).
    const FootswitchEvent& f2 = cs.Foot(1);
    if (f2.rising) kill_fired_ = false;
    if (f2.down && f2.held_ms >= MNEM_LONGPRESS_MS && !kill_fired_) {
      bypassed_ = true;                 // panic always lands in bypass
      panic_active_ = true;             // engage the spin-down-to-silence envelope
      panic_cleared_ = false;
      KillLoop();                       // drop the loop now (silent already); tail fades via env
      freeze_playing_ = false;          // clear the freeze too (freeze_amp_ ramps it out)
      freeze_capturing_ = false;
      kill_fired_ = true;
    }
    if (f2.falling) {
      if (!kill_fired_) { bypassed_ = !bypassed_; panic_active_ = false; }  // tap cancels panic
      kill_fired_ = false;
    }
    send_target_ = bypassed_ ? 0.f : 1.f;

    // Deferred delay-buffer wipe: once the panic env has faded the tail to
    // silence, clear the trail on THIS (control) thread so re-engage is a clean
    // slate with no click (audio thread only raises the request).
    if (panic_clear_req_) {
      memset(mnem_delay_slab, 0, MNEM_DELAY_SAMPLES * sizeof(float));
      memset(mnem_delay2_slab, 0, MNEM_DELAY_SAMPLES * sizeof(float));  // Edge quarter line
      panic_clear_req_ = false;
    }

    UpdateLeds(now, led1, led2);
  }

  // -------------------------------------------------------------------------
  // Audio-rate: fill `wet` with the mono wet output (shell adds dry via K6).
  // -------------------------------------------------------------------------
  // DIAG: the current PLL zone (0-based), -1 when not in PLL mode.
  int DiagPllZone() const { return pll_mode_ ? pll_zone_ : -1; }
  void Process(const float* in, float* wet, size_t size) override {
    const float wp0  = (float)delay_.GetWritePos();
    const float wp2_0 = (float)delay2_.GetWritePos();   // Edge quarter line write base
    // PLL dynamics (B): once per block, the playing's dynamics bend this
    // zone's loop filter by +-MNEM_PLL_DYN_LF_OCT octaves (hard = faster/fuzzier).
    if (pll_mode_ && pll_zone_ >= 0)
      pll_.SetLoopFilterHz(MNEM_PLL_ZONE_LF_HZ[pll_zone_] * exp2f(MNEM_PLL_DYN_LF_OCT * (2.f * pll_dyn_ - 1.f)));

    for (size_t i = 0; i < size; i++) {
      // Audio-rate param smoothing — kills the control-tick (~10 ms) zipper on
      // K2/K3/K4/K5. (K1 is already smoothed by the varispeed glide.)
      fb_sm_     += (fb_gain_       - fb_sm_)     * param_smooth_;
      drive_sm_  += (tape_drive_    - drive_sm_)  * param_smooth_;
      makeup_sm_ += (filter_makeup_ - makeup_sm_) * param_smooth_;
      bbd_out_sm_ += (bbd_out_gain_ - bbd_out_sm_) * param_smooth_;   // BBD output makeup (wet-only)
      lo_sm_     += (lo_ - lo_sm_) * param_smooth_;
      hi_sm_     += (hi_ - hi_sm_) * param_smooth_;
      base_delay_sm_  += (base_delay_  - base_delay_sm_)  * time_smooth_;  // de-jitter K1 before the glide
      base_delay2_sm_ += (base_delay2_ - base_delay2_sm_) * time_smooth_;  // Edge secondary target
      SetFilters(lo_sm_, hi_sm_);   // recompute SVF coeffs from smoothed cutoffs (2 tanf)

      // Loop scratch record (clean input) — capture before any colour. Buffer
      // full raises a flag the control loop treats as a record-end (vestige-style).
      if (loop_scratch_recording_ && loop_rec_write_ < MNEM_LOOP_SAMPLES) {
        loop_rec_buf_[loop_rec_write_++] = in[i];
        if (loop_rec_write_ >= MNEM_LOOP_SAMPLES) loop_rec_full_ = true;
      }

      // Freeze capture (clean input) — continuous circular write into the cap
      // ring, so at release it holds exactly the last MNEM_FREEZE_WIN_MS. The
      // wrap seam is crossfaded by the overlapped grains at playback, not here.
      if (freeze_capturing_) freeze_cap_.Write(in[i]);

      // Gesture ramp (SW1 UP spin-up envelope; DOWN is freeze, not a tape gesture).
      float gt = gesture_engaged_ ? 1.f : 0.f;
      gest_amt_ += (gt - gest_amt_) * (gesture_engaged_ ? gest_atk_coef_ : gest_rel_coef_);
      float time_fac = 1.f + gest_amt_ * (MNEM_GEST_UP_TIMEFAC - 1.f);
      float fb_target = MNEM_GEST_UP_FB;
      target_eff_  = MnemClamp(base_delay_sm_  * time_fac, 1.f, (float)MNEM_DELAY_SAMPLES - 2.f);
      target_eff2_ = MnemClamp(base_delay2_sm_ * time_fac, 1.f, (float)MNEM_DELAY_SAMPLES - 2.f);
      float fb_eff = fb_sm_ + gest_amt_ * (fb_target - fb_sm_);

      // Varispeed glide (THE identity): read taps ease toward their targets.
      read_delay_  += (target_eff_  - read_delay_)  * MNEM_GLIDE_COEF;
      read_delay2_ += (target_eff2_ - read_delay2_) * MNEM_GLIDE_COEF;

      // Tape speed-irregularity (cents, from the degrade engine) integrated to a
      // read-tap position offset (speed deviation -> tape displacement), leaky so
      // a DC offset can't drift the delay time. 0 unless the tape chain is active.
      float cents = degrade_.TapePitchCents();
      flutter_int_ = flutter_int_ * MNEM_FLUTTER_LEAK + cents * MNEM_CENTS_TO_RATE;
      float wobble = flutter_int_;
      const float wp = wp0 + (float)i;

      // Panic spin-down envelope: only engages on the FS2 long-press. Throttling
      // the RECIRCULATION with it guarantees the tail/oscillation/noise die to
      // true silence even at fb>=1. Normal bypass leaves it at 1 (trails ring).
      const float pe_tgt = panic_active_ ? 0.f : 1.f;
      panic_env_ += (pe_tgt - panic_env_) *
                    (pe_tgt > panic_env_ ? panic_rise_coef_ : panic_fall_coef_);
      // Once faded, ask the control thread to wipe the trail (once) for a clean re-engage.
      if (panic_active_ && !panic_cleared_ && panic_env_ < 0.01f) {
        panic_clear_req_ = true; panic_cleared_ = true;
      }

      // Fresh-input send gate (ramped) + loop playback into the delay input.
      send_gain_ += (send_target_ - send_gain_) * send_coef_;
      float loop_s = LoopPlay();

      float delayed;
      if (edge_) {
        // Edge = MID + a secondary line, each with its own feedback loop.
        //   PRIMARY   = quarter x division, IDENTICAL to SW2 MID (full colour).
        //   SECONDARY = quarter x companion ratio, clean lo-fi telephone band,
        //               NO K3, quieter.
        const float wp2 = wp2_0 + (float)i;
        float dd = delay_.ReadFrac(wp - read_delay_ - wobble);      // primary (= MID) read
        float dq = delay2_.ReadFrac(wp2 - read_delay2_);            // secondary read (own delay)

        UpdateNoiseDuck(dd);                             // duck tracks the K3-coloured (primary) line
        dd = Filter(dd); dd = TapeDrive(dd);             // K1 tone + base tape warmth: READ side (K1 heard at once), still in the loop
        dd = degrade_.ColourProcess(dd);                 // K4 colour on the READ side (as in sprawl): heard at once, still in the loop

        float fbsc = FbCtl(dd) * FbDuck(dd);             // controlled-decay + build-up cap (primary-driven)
        float fbd = FbSat(dd * fb_eff * fbsc * panic_env_);  // primary loop: full colour (= MID)
        float xd = in[i] * send_gain_ + loop_s + fbd;
        delay_.Write(xd);

        // secondary loop: lo-fi telephone voice on the FRESH input (outside the
        // feedback): sprawl's wavefolder (fixed) -> the mid band-pass.
        float si = in[i];
        si = si * (1.f - MNEM_EDGE_FOLD_AMT)
           + sinf(si * (1.f + MNEM_EDGE_FOLD_AMT * MNEM_EDGE_FOLD_DRIVE) * 1.5707963f) * MNEM_EDGE_FOLD_LEVEL * MNEM_EDGE_FOLD_AMT;
        { float l, b, h; sec_hp_.Process(si, l, b, h); si = h;   // telephone HP
                         sec_lp_.Process(si, l, b, h); si = l; } // telephone LP
        float fbq = FbSat(dq * fb_eff * fbsc * panic_env_);
        delay2_.Write(si * send_gain_ + fbq);

        // telephone line: K3 frequency shift on its OUTPUT only (feedback above stays unshifted)
        delayed = dd * MNEM_EDGE_DIV_GAIN + tel_shift_.Process(dq) * MNEM_EDGE_SEC_GAIN;
      } else {
        // Single line (SW2 UP tap-division / DOWN PLL).
        float ds = delay_.ReadFrac(wp - read_delay_ - wobble);
        UpdateNoiseDuck(ds);
        ds = Filter(ds);                                 // K1 tone — READ side (heard at once), IN the loop (ages repeats)
        ds = TapeDrive(ds);                              // always-on base tape warmth
        ds = degrade_.ColourProcess(ds);                 // K4 colour on the READ side (as in sprawl): heard at once, still in the loop
        float fb = FbSat(ds * fb_eff * FbCtl(ds) * FbDuck(ds) * panic_env_);
        float src = in[i];
        if (pll_mode_) {
          // SW2 DOWN: the PLL square replaces the input as what gets written.
          // Gate = fast envelope on the input, hard threshold; the square at a
          // FIXED level while open (hard onset, full-level lock glitches = the
          // brittle character). Overall level: the wet trim below.
          const float ia = fabsf(in[i]);
          pll_env_ += (ia > pll_env_ ? pll_gate_atk_ : pll_gate_rel_) * (ia - pll_env_);
          const float gate = (pll_env_ > MNEM_PLL_GATE_THR * detect_) ? 1.f : 0.f;
          // Dynamics: the input envelope in dB, DYN_DB_LO .. DYN_DB_HI -> 0..1
          // (instrument-agnostic); level (A): proportional, see below.
          const float ev = pll_envf_.Process(in[i]);
          float d = (20.f * log10f(ev + 1e-9f) - MNEM_PLL_DYN_DB_LO) / (MNEM_PLL_DYN_DB_HI - MNEM_PLL_DYN_DB_LO);
          d = d < 0.f ? 0.f : (d > 1.f ? 1.f : d);
          pll_dyn_ = d;
          // Tempo-synced HARD tremolo on the PLL (zones 1 + 13 only): on for the
          // first half of every 1/8, off for the second, full depth.
          // Downbeat: the tap, or the gate OPENING (a note after silence) —
          // as vestige's capture onset; legato keeps the running phase.
          if (trem_reset_ || (gate > 0.f && !trem_gate_prev_)) { trem_ph_ = 0.f; trem_reset_ = false; }
          trem_gate_prev_ = gate > 0.f;
          if (trem_k_ > 0 && trem_delay_s_ > 0.f) { trem_ph_ += (float)trem_k_ * MNEM_PLL_TREM_SPEED / trem_delay_s_; if (trem_ph_ >= 1.f) trem_ph_ -= 1.f; }
          const bool trem_on = trem_k_ > 0;
          const float trem = (trem_on && trem_ph_ >= 0.5f) ? MNEM_PLL_TREM_FLOOR : 1.f;   // off phase: attenuated, not silent
          trem_val_ = trem;                                 // applied AFTER the delay (wet only)
          // Level (A): proportional to the playing's envelope, no floor / cap —
          // REF (guitar-ish level) = the old fixed level; bass comes out louder
          // in step with its dry signal.
          src = (pll_.Process(in[i]) * MNEM_PLL_LEVEL * (ev / MNEM_PLL_DYN_REF) * gate
              + in[i] * MNEM_PLL_CLEAN_MIX) * MNEM_PLL_OUT_TRIM;   // trimmed BEFORE the delay (#18: no jump on a mode switch)
        }
        float x = src * send_gain_ + loop_s + fb;
        delay_.Write(x);                                // (tone / warmth / colour: on the read side above)
        // PLL mode: a fixed trim on the WET only (after the loop) brings the
        // hot square down to the playing's level.
        // (+ the zone-1/13 tremolo on the wet only: post-delay, nothing of it
        //  goes back into the loop — pre-delay it smeared through the feedback)
        delayed = ds;                                    // (PLL: trimmed before the delay; tremolo: after the reverb, below)
      }

      // Freeze voice: 2 half-overlapped full-Hann grains loop the captured
      // fragment -> COLA-smooth sustain, wrap seam crossfaded. Summed into wet
      // OUTSIDE the feedback loop (parallel, does not recirculate). Paused in
      // bypass via send_gain_ (like the loop); de-clicked by freeze_amp_.
      float fz = FreezeVoice();

      // BBD output makeup applied to the delay wet only (post-loop, feedback
      // untouched); freeze stays at unity.
      // The panic gate is NOT applied here any more — it is applied after the
      // reverb below, so a panic kills the reverb tail too instead of leaving
      // it ringing. Recirculation is still throttled by panic_env_ inside the
      // loop (the FbSat terms above), which is what guarantees true silence.
      wet[i] = delayed * bbd_out_sm_ + fz;
      panic_blk_[i] = panic_env_ * (pll_mode_ ? trem_val_ : 1.f);   // + the PLL tremolo, post-reverb
    }

    // (panic_blk_ also carries the PLL tremolo: it chops the whole wet AFTER the
    //  reverb, freeze voice included — the builder, 2026-10-08.)
    // K5-CCW reverb: parallel to the delay, OUTSIDE the feedback loop (it must
    // not recirculate — G6). Run unconditionally so the tail never snaps off
    // when the knob leaves the reverb zone; the blend is gated by reverb_amt_
    // and smoothed per sample inside the block. In-place is safe here.
    reverb_.ProcessBlock(wet, size, reverb_amt_, wet);
    for (size_t i = 0; i < size; i++) wet[i] *= panic_blk_[i];
  }

  // Grain scheduler + sum for the freeze voice. Returns the summed, level-ramped,
  // bypass-gated freeze sample (0 when idle).
  inline float FreezeVoice() {
    // Multiband granular freeze: same amp de-click ramp + send gate as the grain
    // path; stops synthesising once fully faded out.
    if (MNEM_FREEZE_MODE != 0) {
      const float amp_tgt = freeze_playing_ ? 1.f : 0.f;
      freeze_amp_ += (amp_tgt - freeze_amp_) * freeze_amp_coef_;
      if (!freeze_playing_ && freeze_amp_ < 1e-4f) { multiband_freeze_.Stop(); return 0.f; }
      float fz = multiband_freeze_.NextSample();
      return fz * freeze_amp_ * MNEM_FREEZE_GAIN * send_gain_;
    }
    // N overlapping full-Hann grains loop the captured window. hop = window / N,
    // so N grains overlap at once; more grains average out the inter-grain beating
    // (the subtle flutter/tremolo of the 2-grain version).
    const size_t hop = freeze_len_ / (size_t)MNEM_FREEZE_GRAINS;
    if (freeze_playing_ && hop > 0) {
      if (freeze_sched_ == 0) {                         // trigger next voice every hop
        freeze_grains_[freeze_voice_].Trigger(
            freeze_play_, freeze_len_, freeze_len_,
            /*reverse*/ false, /*rate*/ 1.f, /*gain*/ 2.f / (float)MNEM_FREEZE_GRAINS,
            /*loops*/ 1, /*alpha*/ 1.0f /*full Hann*/, /*attack_scale*/ 1.f);
        freeze_voice_ = (freeze_voice_ + 1) % MNEM_FREEZE_GRAINS;
      }
      if (++freeze_sched_ >= hop) freeze_sched_ = 0;
    }
    float fz = 0.f;
    for (int g = 0; g < MNEM_FREEZE_GRAINS; g++)
      if (freeze_grains_[g].IsActive()) fz += freeze_grains_[g].Process(freeze_play_);
    // Level ramp (start/stop de-click) + bypass pause (shared send gate).
    const float amp_tgt = freeze_playing_ ? 1.f : 0.f;
    freeze_amp_ += (amp_tgt - freeze_amp_) * freeze_amp_coef_;
    return fz * freeze_amp_ * MNEM_FREEZE_GAIN * send_gain_;
  }

  // mnemonic uses the shell's K6 equal-power mix (dry stays sacrosanct).
  bool OwnsOutput() const override { return false; }
  // In bypass the shell must leave the CLEAN signal fully untouched (K6 must not
  // attenuate the dry). Only the wet trail rings out; the dry is never processed.
  bool Bypassed() const override { return bypassed_; }
  void SetBypass(bool b) override {                  // as an FS2 tap (cancels a panic)
    if (b != bypassed_) { bypassed_ = b; panic_active_ = false; }
  }

  // K3 pre-effect ("a pedal in front", dry + send): click-free on/off — a
  // kind change ramps the old effect out first, then the new one in.
  void PreProcess(float* buf, size_t size) override {
    for (size_t i = 0; i < size; i++) {
      if (pre_kind_ != pre_kind_tgt_ && pre_g_ <= 0.f) pre_kind_ = pre_kind_tgt_;
      const float tgt = (pre_kind_ != 0 && pre_kind_ == pre_kind_tgt_) ? 1.f : 0.f;
      if (pre_g_ < tgt) { pre_g_ += pre_step_; if (pre_g_ > tgt) pre_g_ = tgt; }
      else if (pre_g_ > tgt) { pre_g_ -= pre_step_; if (pre_g_ < tgt) pre_g_ = tgt; }
      pre_mix_ += (pre_mix_tgt_ - pre_mix_) * pre_mix_coef_;   // (smoothed: no zipper from the 10 ms knob tick)
      if (pre_g_ > 0.f) {
        const float x = buf[i];
        const float y = (pre_kind_ == 1) ? phaser_.Process(x) * MNEM_PHASER_MAKEUP
                                         : flanger_.Process(x) * MNEM_FLANGER_MAKEUP;
        buf[i] = x + (y - x) * pre_g_ * pre_mix_;
      }
    }
  }

 private:
  // ---- tone filter (in the loop): 24 dB HP -> 24 dB LP -------------------
  void SetFilters(float lo, float hi) {
    lo = MnemClamp(lo, MNEM_FILT_FMIN, MNEM_FILT_FMAX);
    hi = MnemClamp(hi, lo, MNEM_FILT_FMAX);             // keep hi >= lo
    hp1_.Set(lo, MNEM_FILTER_RES_Q, sr_); hp2_.CopyCoefFrom(hp1_);  // 1 tanf, both HP stages
    lp1_.Set(hi, MNEM_FILTER_RES_Q, sr_); lp2_.CopyCoefFrom(lp1_);  // 1 tanf, both LP stages
  }
  inline float Filter(float x) {
    float lp, bp, hp;
    hp1_.Process(x, lp, bp, hp);  x = hp;               // HP stage 1
    hp2_.Process(x, lp, bp, hp);  x = hp;               // HP stage 2 (24 dB/oct)
    lp1_.Process(x, lp, bp, hp);  x = lp;               // LP stage 1
    lp2_.Process(x, lp, bp, hp);                        // LP stage 2 (24 dB/oct)
    return lp * makeup_sm_;                             // smoothed narrow-band center makeup
  }
  inline float TapeDrive(float x) {                     // unity small-signal, soft peaks
    float d = drive_sm_;
    return tanhf(x * d) / d;
  }
  // Bypass noise-duck: follow the (coloured) trail envelope; in bypass, once it
  // decays toward the engine's noise floor, duck the injected hiss so it dies
  // WITH the trail. Threshold rides the floor -> tracks K3. Sets the engine gate;
  // must be called before ColourProcess. Watches the K3-coloured line's read.
  inline void UpdateNoiseDuck(float trail_sample) {
    const float ta = fabsf(trail_sample);
    trail_env_ += (ta > trail_env_ ? ngate_env_atk_ : ngate_env_rel_) * (ta - trail_env_);
    float ng_tgt = 1.f;
    if (bypassed_) {
      const float thr = degrade_.NoiseFloorLin() * MNEM_NGATE_MARGIN;
      ng_tgt = (trail_env_ > thr) ? 1.f : 0.f;
    }
    noise_gate_ += (ng_tgt - noise_gate_) * (ng_tgt > noise_gate_ ? ngate_open_ : ngate_close_);
    degrade_.SetNoiseGate(noise_gate_);
  }
  inline float FbSat(float v) {                         // feedback-path compression (bloom)
    return tanhf(v * MNEM_FB_DRIVE) / MNEM_FB_DRIVE;
  }
  // Controlled-decay feedback scale: downward expansion driven by the recirculating
  // signal's envelope. ~1 while loud (strong initial repeats), drops below the knee
  // so the quiet tail decays faster. `read` = the delay read that feeds back.
  inline float FbCtl(float read) {
    fb_env_ += (fabsf(read) - fb_env_) * fb_env_coef_;
    float ctl = fb_env_ / (fb_env_ + MNEM_FB_CTL_KNEE);   // ->1 loud, ->0 quiet
    return 1.f - MNEM_FB_CTL_AMT * (1.f - ctl);
  }
  // Feedback build-up ducker (Sprawl-style): a SLOW-attack envelope on the loop
  // read drives a 1:inf attenuation of the feedback gain once the SUSTAINED loop
  // level exceeds a threshold — so a runaway/self-oscillation is capped to a
  // controlled simmer, while transients, normal repeats, and K1 sweeps (all
  // faster than the ~500 ms attack) pass untouched. This is the level control;
  // the fast ducker we removed earlier caused the "drown" precisely because its
  // attack was fast enough to react to those transients.
  inline float FbDuck(float read) {
    const float a = fabsf(read);
    fb_duck_env_ += ((a > fb_duck_env_) ? fb_duck_atk_ : fb_duck_rel_) * (a - fb_duck_env_);
    return (fb_duck_env_ > MNEM_FB_DUCK_THR) ? (MNEM_FB_DUCK_THR / fb_duck_env_) : 1.f;
  }

  // ---- loop (two-slab scratch -> playback; REPLACE, not overdub) ---------
  void CommitLoopFromScratch() {
    loop_scratch_recording_ = false;
    if (loop_rec_write_ == 0) return;                   // nothing recorded
    float* tmp = loop_play_buf_;                        // swap: scratch becomes the loop
    loop_play_buf_ = loop_rec_buf_;
    loop_rec_buf_  = tmp;
    loop_len_  = loop_rec_write_;
    loop_read_ = 0;
    loop_gain_ = 0.f; loop_gain_target_ = 1.f;          // fade in
    loop_playing_ = true;
  }

  // ---- freeze (two-slab scratch -> grain playback; EHX-style) ------------
  // Swap the freshly-captured ring in as the playback ring (so a new capture
  // can't overwrite what's playing), reset the grain scheduler, latch playing.
  void CommitFreeze() {
    // Multiband freeze: extract the whole captured window chronologically
    // (oldest→newest from the ring's write pos) and hand it to the grain clouds.
    if (MNEM_FREEZE_MODE != 0) {
      const size_t wp = freeze_cap_.GetWritePos();
      for (int i = 0; i < (int)MNEM_FREEZE_SAMPLES; i++)
        mnem_freeze_chrono[i] = freeze_cap_.ReadAbs(wp + (size_t)i);
      multiband_freeze_.Commit(mnem_freeze_chrono, (int)MNEM_FREEZE_SAMPLES);
    }
    RingBuffer tmp = freeze_play_;                      // swap: capture becomes playback
    freeze_play_ = freeze_cap_;
    freeze_cap_  = tmp;
    freeze_len_  = MNEM_FREEZE_SAMPLES;                 // loop the whole captured window
    freeze_sched_ = 0;                                  // scheduler triggers voice 0 first
    freeze_voice_ = 0;
    for (int g = 0; g < MNEM_FREEZE_GRAINS; g++) freeze_grains_[g].Reset();  // drop old freeze's grains
    freeze_playing_ = true;                             // freeze_amp_ ramps up from here
  }
  inline float LoopPlay() {
    if (!loop_playing_ || loop_len_ == 0 || bypassed_) return 0.f;  // paused in bypass
    size_t p = loop_read_;
    float s = loop_play_buf_[p];
    size_t xf = loop_xfade_samps_;
    if (loop_len_ > 2 * xf && p >= loop_len_ - xf) {    // seam crossfade at wrap
      float frac = (float)(p - (loop_len_ - xf)) / (float)xf;
      s = s * (1.f - frac) + loop_play_buf_[p - (loop_len_ - xf)] * frac;
    }
    if (++loop_read_ >= loop_len_) loop_read_ = 0;
    loop_gain_ += (loop_gain_target_ - loop_gain_) * loop_fade_coef_;
    return s * loop_gain_;
  }

  // ---- tap tempo (sets the quarter note; used by SW2 MID + DOWN) --------
  void RegisterTap(uint32_t t) {                        // t = the downpress timestamp
    if (last_tap_ms_ != 0) {
      uint32_t iv = t - last_tap_ms_;
      if (iv >= MNEM_TAP_MIN_MS && iv <= MNEM_TAP_WINDOW_MS) {
        if (iv > MNEM_TAP_MAX_MS) iv = MNEM_TAP_MAX_MS;
        tap_iv_[tap_wr_ % MNEM_TAP_MEDIAN_N] = iv;
        tap_wr_++;
        int cnt = tap_wr_ < MNEM_TAP_MEDIAN_N ? tap_wr_ : MNEM_TAP_MEDIAN_N;
        quarter_ms_ = MedianMs(cnt);
        have_tempo_ = true;
      } else {                                          // gap too long -> new gesture
        tap_wr_ = 0;
      }
    }
    last_tap_ms_ = t;
  }
  float MedianMs(int cnt) {
    float tmp[MNEM_TAP_MEDIAN_N];
    for (int i = 0; i < cnt; i++) tmp[i] = (float)tap_iv_[i];
    for (int i = 1; i < cnt; i++) {                     // insertion sort
      float v = tmp[i]; int j = i - 1;
      while (j >= 0 && tmp[j] > v) { tmp[j + 1] = tmp[j]; j--; }
      tmp[j + 1] = v;
    }
    return tmp[cnt / 2];
  }

  // ---- kill --------------------------------------------------------------
  // Panic drops the loop immediately (already silent in bypass); the delay
  // trail is NOT wiped here — the panic envelope fades it to silence first,
  // then the control thread wipes the buffer (deferred, click-free).
  void KillLoop() {
    loop_len_ = 0; loop_playing_ = false; loop_scratch_recording_ = false;
  }

  // ---- LEDs --------------------------------------------------------------
  void UpdateLeds(uint32_t now, daisy::Led& led1, daisy::Led& led2) {
    float delay_ms = read_delay_ / sr_ * 1000.f;
    if (delay_ms < 50.f) delay_ms = 50.f;
    if (now >= clock_next_ms_) {
      clock_on_until_ = now + (uint32_t)MNEM_LED_CLOCK_ON_MS;
      clock_next_ms_  = now + (uint32_t)delay_ms;
    }
    led1.Set(now < clock_on_until_ ? 1.f : 0.f);

    float l2;
    bool fast = ((now / 120) % 2) == 0;
    bool slow = ((now / 400) % 2) == 0;
    bool rec = loop_scratch_recording_ && f1_gesture_committed_;  // confirmed loop record
    if (rec)                  l2 = 1.f;                        // solid while recording
    else if (loop_len_ > 0) { l2 = bypassed_ ? (slow ? 0.25f : 0.f)   // loop + bypass: dim flash
                                             : (fast ? 1.f : 0.f); }  // loop armed: rapid flash
    else                      l2 = bypassed_ ? 0.f : 1.f;            // active solid / bypass off
    led2.Set(l2);
  }

  // SW2-UP knob-time mapping (ms). Reused to seed the tap tempo from K1 before
  // any tap is tracked (avoids a 0/stale leading edge in the division modes).
  inline float KnobTimeMs(float knob) const {
    float kt = powf(knob, MNEM_TIME_CURVE);
    return MNEM_TIME_MIN_MS * powf(MNEM_TIME_MAX_MS / MNEM_TIME_MIN_MS, kt);
  }

  int QuantizeDivision(float knob) {
    int raw = (int)(knob * MNEM_DIV_COUNT);
    if (raw >= MNEM_DIV_COUNT) raw = MNEM_DIV_COUNT - 1;
    if (raw < 0) raw = 0;
    float stepw = 1.f / MNEM_DIV_COUNT;
    float lo = div_idx_ * stepw, hi = (div_idx_ + 1) * stepw;
    if (knob < lo - MNEM_DIV_HYST || knob > hi + MNEM_DIV_HYST) div_idx_ = raw;
    return div_idx_;
  }

  // ---- state -------------------------------------------------------------
  float sr_ = MNEM_SR;
  RingBuffer delay_;
  RingBuffer delay2_;                 // Edge quarter (support) line

  // varispeed (primary line)
  float base_delay_ = 0.f, base_delay_sm_ = 0.f, target_eff_ = 0.f, read_delay_ = 0.f;
  float time_smooth_ = 0.004f;
  // Edge secondary line: own delay target + glide (lo-fi telephone support voice)
  float base_delay2_ = 0.f, base_delay2_sm_ = 0.f, target_eff2_ = 0.f, read_delay2_ = 0.f;
  MnemSVF     sec_hp_, sec_lp_;           // telephone band-pass
  bool  snap_ = true;

  // feedback / drive — targets set at control rate, *_sm_ smoothed at audio rate
  float fb_gain_ = 0.f, tape_drive_ = MNEM_TAPE_DRIVE;
  // K5-CCW reverb (shared core block; decay swept in Controls).
  CloudsReverb48k<CT3_BLOCK_SIZE> reverb_;
  float reverb_amt_ = 0.f;
  float panic_blk_[CT3_BLOCK_SIZE] = {};   // per-sample panic env, applied post-reverb
  float fb_sm_ = 0.f, drive_sm_ = MNEM_TAPE_DRIVE;
  // controlled-decay: envelope of the recirculating signal -> downward expansion
  float fb_env_ = 0.f, fb_env_coef_ = 0.f;
  // feedback build-up ducker (Sprawl-style, slow attack) -> caps sustained loop level
  float fb_duck_env_ = 0.f, fb_duck_atk_ = 0.f, fb_duck_rel_ = 0.f;

  // tone filter (in loop): 24 dB HP (hp1->hp2) then 24 dB LP (lp1->lp2) + makeup
  MnemSVF hp1_, hp2_, lp1_, lp2_;
  float   lo_ = 2000.f, hi_ = 2000.f;          // cutoff targets
  float   lo_sm_ = 2000.f, hi_sm_ = 2000.f;    // smoothed cutoffs (drive the SVFs)
  float   filter_makeup_ = 1.f, makeup_sm_ = 1.f;

  // degrade (K3): bipolar BBD/Tape engine + tape-speed read-tap integrator
  MnemDegrade degrade_;
  float flutter_int_ = 0.f;

  // gestures
  bool  gesture_engaged_ = false;
  int   gest_dir_ = +1;
  float gest_amt_ = 0.f, gest_atk_coef_ = 0.f, gest_rel_coef_ = 0.f;

  // FS1 unified state machine
  int      f1_mode_ = 0;                 // SW1 latched at downpress
  uint32_t f1_down_ms_ = 0;
  bool     f1_gesture_committed_ = false;
  bool     loop_committed_this_press_ = false;

  // bypass / send gate
  bool  bypassed_ = false, kill_fired_ = false;
  float send_gain_ = 1.f, send_target_ = 1.f, send_coef_ = 0.f;
  // panic spin-down envelope (gates wet output + feedback -> true silence).
  // Engaged ONLY by the FS2 long-press; normal bypass leaves it at 1 (trails ring).
  bool  panic_active_ = false, panic_cleared_ = false;
  volatile bool panic_clear_req_ = false;   // audio->control: clear the delay buffer once faded
  float panic_env_ = 1.f, panic_rise_coef_ = 0.f, panic_fall_coef_ = 0.f;
  // bypass noise-duck: trail follower -> ducks the degrade engine's hiss to
  // silence once the trail decays into the noise floor (bypass only).
  float trail_env_ = 0.f, noise_gate_ = 1.f;
  float ngate_env_atk_ = 0.f, ngate_env_rel_ = 0.f, ngate_open_ = 0.f, ngate_close_ = 0.f;
  float param_smooth_ = 0.004f;          // audio-rate smoother for K2-K5 params
  // BBD output makeup (K3 CCW): depth-dependent wet-output gain, post-loop
  float bbd_out_gain_ = 1.f, bbd_out_sm_ = 1.f;

  // loop (two-slab scratch/playback, pointer-swap commit; REPLACE not overdub)
  float* loop_play_buf_ = nullptr;
  float* loop_rec_buf_  = nullptr;
  bool   loop_scratch_recording_ = false, loop_playing_ = false;
  volatile bool loop_rec_full_ = false;
  size_t loop_len_ = 0, loop_rec_write_ = 0, loop_read_ = 0, loop_xfade_samps_ = 0;
  float  loop_gain_ = 0.f, loop_gain_target_ = 0.f, loop_fade_coef_ = 0.f;

  // freeze (SW1 DOWN): two-slab pointer-swap; grain-looped sustained voice
  // summed into wet, OUTSIDE the feedback loop. Latches until re-frozen/panic.
  RingBuffer freeze_play_, freeze_cap_;         // play = grains read · cap = circular capture
  GrainVoice freeze_grains_[MNEM_FREEZE_GRAINS];
  MultibandFreeze multiband_freeze_;                    // the freeze engine (SW1 DOWN)
  bool   freeze_capturing_ = false, freeze_playing_ = false;
  size_t freeze_len_ = 0;                        // captured fragment length (samples)
  size_t freeze_sched_ = 0;                     // half-period grain scheduler counter
  int    freeze_voice_ = 0;                     // next grain voice to (re)trigger
  float  freeze_amp_ = 0.f, freeze_amp_coef_ = 0.f;  // start/stop de-click ramp

  // tap tempo
  uint32_t last_tap_ms_ = 0;
  uint32_t tap_iv_[MNEM_TAP_MEDIAN_N] = {0};
  int   tap_wr_ = 0;
  bool  have_tempo_ = false;
  float quarter_ms_ = 400.f;
  int   div_idx_ = MNEM_DIV_NOON;

  // Edge dual-tap (SW2 MID)
  bool  edge_ = false;      // two delay lines (Edge)
  // PLL mode (SW2 DOWN): one line, gated PLL square written instead of the input
  bool  pll_mode_ = false;
  Pll4046 pll_;
  Phaser  phaser_;                    // K3 pre-effect CCW (SW2 UP)
  FreqShifter tel_shift_;             // K3 (SW2 MID): telephone-line frequency shift
  int   tel_step_ = 0;                // its quantised step: 0 off, -13..-1 down, 1..13 up
  Flanger flanger_;                   // K3 pre-effect CW (SW2 UP)
  volatile int pre_kind_tgt_ = 0;     // 0 off · 1 phaser · 2 flanger (set in Controls)
  int   pre_kind_ = 0;                // the one currently running
  float pre_g_ = 0.f, pre_step_ = 0.f;
  float pre_mix_tgt_ = 0.f, pre_mix_ = 0.f, pre_mix_coef_ = 0.f;   // fade-in mix
  float pll_env_ = 0.f, pll_gate_atk_ = 0.f, pll_gate_rel_ = 0.f;
  float trem_ph_ = 0.f, trem_delay_s_ = 0.f;       // PLL tremolo phase (cycles) + the delay time (samples)
  int   trem_k_ = 0;                                 // tremolo cycles per delay (0 off, 2, 3)
  volatile bool trem_reset_ = false;
  bool  trem_gate_prev_ = false;
  float trem_val_ = 1.f;                             // this sample's tremolo gain (post-delay)                     // the PLL gate one sample ago (tremolo downbeat)
  float detect_ = 1.f;                               // SetDetect
  int   pll_zone_ = -1;                              // K3 zone (its loop filter, set per block)
  EnvFollower pll_envf_;                             // PLL dynamics: input envelope (MoogerFooger)
  float pll_dyn_ = 0.f;                              //  -> 0..1

  // modes / leds
  int sw1_ = 0, sw2_ = 0;
  uint32_t clock_next_ms_ = 0, clock_on_until_ = 0;
};
