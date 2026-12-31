// app_facts.cpp — what the modules really do at a knob position, for the test of
// the editor's value texts (app/src/modules/*.ts, app/test/values.test.ts).
//
//   -DM_BORDUN (add -DNT3_INSTRUMENT_GUITAR for the guitar profile) | M_SCHISM |
//   M_SPRAWL | M_ARMITAGE | M_MNEMONIC | M_VESTIGE        (one module per build)
//
// Prints one JSON row per fact:
//   [module, sw1, sw2, knob index, raw position, raw position of knob 1, name, value]
// The module's own Controls() / parameter functions run and their results are read
// from its members. Marked "copied": the module computes the value inside
// Process(), so the formula stands here again, with the module's own constants.
// Run by tools/app-facts.sh; its output is committed as app/test/facts.json.

#include "../../pedals/unified/prelude.h"
#include <vector>
uint32_t daisy::System::now_ms = 1000;

#define private public
#define protected public
namespace mod {
#if defined(M_BORDUN) || defined(M_SCHISM)
#include "../../pedals/nitrotron3m/constants.h"
#include "../../pedals/nitrotron3m/nt3_shared.h"
#include "../../pedals/nitrotron3m/modules/bordun.h"
#include "../../pedals/nitrotron3m/modules/schism.h"
#elif defined(M_ARMITAGE)
#include "../../pedals/nitrolab/constants.h"
#include "../../pedals/nitrolab/modules/explorer.h"
#else
#include "../../pedals/chronotron3/constants.h"
#if defined(M_SPRAWL)
#include "../../pedals/chronotron3/modules/sprawl.h"
#elif defined(M_MNEMONIC)
#include "../../pedals/chronotron3/modules/mnemonic.h"
#elif defined(M_VESTIGE)
#include "../../pedals/chronotron3/modules/vestige.h"
#endif
#endif
}  // namespace mod
#undef private
#undef protected
using namespace mod;

static const char* g_mod = "";
static int   g_a, g_b;
static float g_k1 = .5f;
static void Out(int knob, float raw, const char* name, double v) {
  printf("[\"%s\",%d,%d,%d,%.4f,%.4f,\"%s\",%.6g],\n", g_mod, g_a, g_b, knob, raw, g_k1, name, v);
}
static const std::vector<float>& Grid() {
  static std::vector<float> g;
  if (g.empty()) for (int i = 0; i <= 32; i++) g.push_back((float)i / 32.f);   // exact noon, both ends
  return g;
}
#define EACH_SW for (g_a = 0; g_a < 3; g_a++) for (g_b = 0; g_b < 3; g_b++)
[[maybe_unused]] static ControlSurface At(int knob, float raw) {
  ControlSurface c; c.sw[0] = g_a; c.sw[1] = g_b; c.knob[0] = g_k1; c.knob[knob] = raw; return c;
}

int main() {
#if defined(M_BORDUN)
  g_mod = NT3_GUITAR ? "bordun-guitar" : "bordun";
  EACH_SW for (float r : Grid()) {
    const float x = RemapKnob(r);
    Out(0, r, "semi", MapDetuneKnob(x, 12));
    Out(1, r, g_b < 2 ? "octave" : "octaves_added", Quantize(x, 7) + MODE_A_K2_OCTAVE_SHIFT - (g_b < 2 ? 0 : 1));
    if (NT3_GUITAR) continue;
    Out(2, r, "cents", Mapf(x, -50.f, 50.f));                                     // copied from here on
    if (g_a == 1) { if (x < .5f) Out(3, r, "lowpass_hz", MapCutoff(2.f * x)); else Out(3, r, "fold", (x - .5f) * 2.f); }
    else if (x <= .5f) Out(3, r, "lowpass_hz", MODE_A_LP_FLOOR_HZ * powf(MODE_A_LP_MAX_HZ / MODE_A_LP_FLOOR_HZ, x / .5f));
    else Out(3, r, "highpass_hz", MODE_A_HPF_MIN_HZ * powf(MODE_A_HPF_MAX_HZ / MODE_A_HPF_MIN_HZ, (x - .5f) / .5f));
    const float dz = MODE_A_K5_DEADZONE;
    if (x > .5f + dz) Out(4, r, "fm", powf((x - .5f - dz) / (.5f - dz), MODE_A_FM_DEPTH_CURVE));
    if (x < .5f - dz) {
      const float t = (.5f - dz - x) / (.5f - dz);
      if (g_a == 0) { Out(4, r, "voices", t < MODE_A_UNISON_V3_END ? 3 : t < MODE_A_UNISON_V5_END ? 5 : 7);
                      Out(4, r, "detune", MODE_A_UNISON_DETUNE_CENTS_MIN + t * (MODE_A_UNISON_DETUNE_CENTS_MAX - MODE_A_UNISON_DETUNE_CENTS_MIN)); }
      if (g_a == 1) { int n = 1; for (int v = 1; v < MODE_A_UNISON_VOICES; v++) n += t >= (float)v / (float)MODE_A_UNISON_VOICES; Out(4, r, "chord", n); }
      if (g_a == 2) { const float F = MODE_C_SYNTH_PWM_DEPTH_FRAC;
        if (t < F) Out(4, r, "pwm_depth", t / F);
        else Out(4, r, "pwm_hz", MODE_C_SYNTH_PWM_LFO_HZ_MIN + (t - F) / (1.f - F) * (MODE_C_SYNTH_PWM_LFO_HZ_MAX - MODE_C_SYNTH_PWM_LFO_HZ_MIN)); }
    }
  }
#elif defined(M_SCHISM)
  g_mod = "schism";
  EACH_SW for (float r : Grid()) {
    const float x = RemapKnob(r);
    float s = (x - .5f) * 2.f; if (fabsf(s) < K3_DEADZONE) s = 0.f;               // copied
    static decltype(((Schism*)nullptr)->phaser_c) ph; static bool once = false; if (!once) { ph.Init(48000.f); once = true; }
    if (g_b == 0) {
      Out(0, r, "hz", MapCutoffModeC(x));
      if (s != 0.f) Out(2, r, s < 0.f ? "env_slow" : "env_fast", powf((fabsf(s) - K3_DEADZONE) / (1.f - K3_DEADZONE), MODE_C_K3_CURVE));
    } else if (g_b == 1) {
      Out(1, r, "size", GRENDEL_SIZE_MIN + x * (GRENDEL_SIZE_MAX - GRENDEL_SIZE_MIN));
    } else {
      ph.SetParams(x, .5f, 0.f); Out(0, r, "hz", ph.fc_center_);
      ph.SetParams(.5f, x, 0.f); if (fabsf(ph.wet_g_) > 1e-3f) Out(1, r, ph.wet_g_ > 0.f ? "notch" : "peak", fabsf(ph.wet_g_));
      if (s != 0.f) { ph.SetParams(.5f, .5f, s); Out(2, r, s < 0.f ? "tri_hz" : "random_hz", ph.lfo_rate_hz_); }
    }
    if (g_a == 1) { int z = (int)(x * (float)SCH_PLL_ZONES); if (z > SCH_PLL_ZONES - 1) z = SCH_PLL_ZONES - 1; Out(3, r, "pll", z + 1); }
    if (g_a == 2) {
      const float lo = .5f - MODE_C_SYNTH_SAW_PLATEAU, F = MODE_C_SYNTH_PWM_DEPTH_FRAC;
      if (x < lo) { const float t = (lo - x) / lo; Out(3, r, "saws", t < MODE_C_SYNTH_HYPER_V3_END ? 3 : t < MODE_C_SYNTH_HYPER_V5_END ? 5 : 7);
                    Out(3, r, "detune", MODE_C_SYNTH_DETUNE_CENTS_MIN + t * (MODE_C_SYNTH_DETUNE_CENTS_MAX - MODE_C_SYNTH_DETUNE_CENTS_MIN)); }
      if (x >= .5f) { const float t = (x - .5f) / .5f;
        if (t < F) Out(3, r, "pwm_depth", t / F);
        else Out(3, r, "pwm_hz", MODE_C_SYNTH_PWM_LFO_HZ_MIN + (t - F) / (1.f - F) * (MODE_C_SYNTH_PWM_LFO_HZ_MAX - MODE_C_SYNTH_PWM_LFO_HZ_MIN)); }
    }
    Out(4, r, "gain", x < .5f ? MODE_C_DRIVE_MIN + x * 2.f * (1.f - MODE_C_DRIVE_MIN) : 1.f + (x - .5f) * 2.f * (MODE_C_DRIVE_MAX - 1.f));
  }
#elif defined(M_SPRAWL)
  g_mod = "sprawl";
  Sprawl* m = new Sprawl(); m->Init(48000.f);
  EACH_SW for (float r : Grid()) for (int i = 0; i < 5; i++) {
    SprawlControls c = {}; c.k1 = c.k2 = c.k3 = c.k4 = c.k5 = .5f; c.sw1 = g_a; c.sw2 = g_b; c.tap_samples = -1.f;
    (&c.k1)[i] = r;
    const SprawlParams p = m->DeriveParams(c);
    if (i == 0) {
      if (g_b == 0) Out(0, r, "semi", K1ToSemi(p.k1, 12));
      if (g_b == 1) { int n = 0; for (int j = 1; j < NUM_RES; j++) if (abs(RESONANCES[j] - K1ToSemi(p.k1, 36)) < abs(RESONANCES[n] - K1ToSemi(p.k1, 36))) n = j; Out(0, r, "around", RESONANCES[n]); }
      if (g_b == 2) Out(0, r, "shift_hz", -m->b_shifter_.inc_ / m->b_shifter_.inv_sr_);
    }
    if (i == 1) { if (p.live_grain) Out(1, r, "live", 1); else Out(1, r, p.buf_reverse ? "echo_rev_ms" : "echo_fwd_ms", p.base_delay / 48.0); }
    if (i == 2 && p.k3mag > 0.f) Out(2, r, p.cloud_mode ? "smear" : "glitch", p.k3mag);
    if (i == 3 && g_a == 0) { if (p.fold_amt > 0.f) Out(3, r, "fold", p.fold_amt); else Out(3, r, "crush_hz", 48000.f / p.decim_rate); }
    if (i == 3 && g_a == 2) { if (p.k4 < .3f) Out(3, r, "trem_hz", p.ringmod_inc * 48000.f); else Out(3, r, "ring", p.ringmod_inc * 48000.f / MidiToFreq(m->tracker_.GetMidiNote())); }
    if (i == 4 && g_b == 2) { if (p.reverb_amt > 0.f) Out(4, r, "reverb", p.reverb_amt); if (p.feedback_amt > 0.f) Out(4, r, "feedback", p.feedback_amt / FEEDBACK_MAX); }
  }
#elif defined(M_ARMITAGE)
  using namespace explorer_k;
  g_mod = "armitage";
  EACH_SW for (g_k1 = 0.02f; g_k1 < 1.f; g_k1 += .08f) for (int i = 0; i < 5; i++) for (float r : Grid()) {
    if (g_b != 1 || (i == 0 && g_k1 > .03f)) continue;                             // SW2 only moves the octave
    if (g_a == 0 && i && g_k1 > .03f) continue;
    static Explorer* m = nullptr; if (!m) { m = new Explorer(); m->Init(48000.f); }
    daisy::Led l1, l2; ControlSurface c = At(i, r); m->Controls(c, l1, l2);
    const float x = RemapKnob(c.knob[i]), k1 = RemapKnob(c.knob[0]);
    const int down = Quantize(k1, EXP_N_DOWN);
    const float keep = g_k1; if (i == 0) g_k1 = r;
    if (i == 0) Out(0, r, g_a == 0 ? "ratio" : g_a == 1 ? "table" : "model", g_a == 0 ? EXP_FM_RATIOS[m->rfmc_i_t_] : g_a == 1 ? Quantize(k1, EXP_N_MID) : down);
    if (i == 1 && g_a == 1 && Quantize(k1, EXP_N_MID) < 2) Out(1, r, "q", Explorer::TbAnalogQ(x));
    if (i == 1 && g_a == 2) {
      if (down == 2) Out(1, r, "semi", m->ish_t_);
      else { const auto p = m->Derive(m->var_t_ >> 6, 0, x, .5f, 0.f, 0.f, 0.f); Out(1, r, down ? "shift_hz" : "harmonic", down ? p.a : p.a); }
    }
    if (i == 2 && g_a == 1) Out(2, r, "hz", Explorer::TfFc(x));
    if (i == 2 && g_a == 2 && down == 2) Out(2, r, "cents", (2.f * x - 1.f) * EXP_IS_DETUNE_CENTS);        // copied
    if (i == 3 && g_a < 2) { const float t4 = 2.f * x - 1.f; m->te_.t = 9.f; m->TouchEnvUpdate(m->te_, false, t4); Out(3, r, t4 <= 0.f ? "closes_s" : "opens_s", t4 <= 0.f ? m->te_.Td : m->te_.Tr); }
    if (i == 4 && g_a < 2) { m->k5s_ = x; m->var_ = m->var_t_; m->lfo_u_ = 9.f; m->LfoUpdate(false); if (fabsf(2.f * x - 1.f) > 1e-3f) Out(4, r, x < .5f ? "tri_hz" : "steps_hz", m->lfo_inc_ * m->sr8_); }
    g_k1 = keep;
  }
#elif defined(M_MNEMONIC)
  g_mod = "mnemonic";
  EACH_SW for (int i = 0; i < 5; i++) for (float r : Grid()) {
    if (g_a) continue;                                                             // SW1 only changes FS1
    Mnemonic* m = new Mnemonic(); m->Init(48000.f);                                // fresh: steps have hysteresis
    daisy::Led l1, l2; ControlSurface c = At(i, r); m->Controls(c, l1, l2);
    const float x = RemapKnob(r);
    if (i == 0) Out(0, r, x < .5f ? "lowpass_hz" : "highpass_hz", x < .5f ? m->hi_ : m->lo_);
    if (i == 1) Out(1, r, "division", MNEM_DIV_RATIOS[m->QuantizeDivision(x)]);
    if (i == 2 && g_b == 0 && m->pre_kind_tgt_) Out(2, r, m->pre_kind_tgt_ == 1 ? "phaser_hz" : "flanger_hz", m->pre_kind_tgt_ == 1 ? m->phaser_.lfo_rate_hz_ : m->flanger_.inc_ * m->flanger_.sr_);
    if (i == 2 && g_b == 1) Out(2, r, "shift_hz", -m->tel_shift_.inc_ / m->tel_shift_.inv_sr_);
    if (i == 2 && g_b == 2) Out(2, r, "pll", m->pll_zone_ + 1);
    if (i == 4 && m->reverb_amt_ > 0.f) Out(4, r, "reverb", powf(m->reverb_amt_ / MNEM_REVERB_AMT_MAX, 1.f / MNEM_REVERB_AMT_CURVE));
    if (i == 4 && m->reverb_amt_ <= 0.f && m->fb_gain_ > 0.f) Out(4, r, "feedback", m->fb_gain_);
    delete m;
  }
#elif defined(M_VESTIGE)
  g_mod = "vestige";
  EACH_SW for (int i = 0; i < 5; i++) for (float r : Grid()) {
    Vestige* m = new Vestige(); m->Init(48000.f);
    daisy::Led l1, l2; ControlSurface c = At(i, r); m->Controls(c, l1, l2);
    if (i == 0 && m->k1_side_) Out(0, r, m->k1_side_ < 0 ? "half" : "double", m->k1_x_);
    if (i == 1) { if (m->tgrid_.InFreeZone()) Out(1, r, "free", 1); else Out(1, r, g_a == 2 ? "time_ms" : m->rev_play_ ? "time_rev_ms" : "time_fwd_ms", m->tgrid_.T() / 48.0); }
    if (i == 2) {
      if (g_b == 0 && m->rhy_level_ > 0.f) Out(2, r, m->rhy_side_ == kRhyCw ? "odd" : "timeline", m->rhy_level_);
      if (g_b == 1 && m->dg_level_ > 0.f) Out(2, r, "degrade", m->dg_level_);
      if (g_b == 1 && m->err_level_[0] > 0.f) Out(2, r, "errors", m->err_level_[0]);
      if (g_b == 2 && m->shut_kind_tgt_ == 1) Out(2, r, "pulses", m->shut_ratio_);
      if (g_b == 2 && m->shut_kind_tgt_ == 2) { Out(2, r, "hits", VESTIGE_SHUT_EU_K[m->shut_pat_]); Out(2, r, "of", VESTIGE_SHUT_EU_STEPS[m->shut_pat_]); }
    }
    if (i == 4) {
      if (g_a < 2 && m->rep_n_ > 0) Out(4, r, "repeats", m->rep_n_ * m->rep_mult_);
      if (g_a == 2 && m->sus_s_ > 0.f) Out(4, r, "sustain_s", m->sus_s_);
      if (m->atk_inc_ < 1.f / (VESTIGE_FADE_MIN_S * 48000.f) * .99f) Out(4, r, "fade_s", 1.f / (m->atk_inc_ * 48000.f));
    }
    delete m;
  }
#endif
}
