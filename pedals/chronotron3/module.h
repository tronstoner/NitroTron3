#pragma once
//
// ChronoTron3 — Module interface (the swappable unit).
//
// A module = one selectable mode (vestige / mnemonic / sprawl). It owns its
// control mapping, its footswitch policy, and its DSP. The shell (main.cpp)
// owns: SW3 mode selection, the K6 dry/wet mix (equal-power), presets, and the
// both-footswitch gestures (preset mode, bootloader; preset_layer.h). Everything else on the surface is the
// active module's to define.
//
// Requires daisy.h + hothouse.h + control_surface.h included before this file.
//
// Two rates:
//   Controls() — control-rate, called from the main loop each Tick (~10 ms),
//                after the shell has Tick()'d the ControlSurface. Read knobs /
//                switches / footswitch events, update LEDs, set params.
//   Process()  — audio-rate, called from the audio callback each block. Produce
//                mono WET output; the shell crossfades dry/wet via K6.

// What makes up a module's sound besides knobs and toggles. Stored with the
// current sound and the presets; the shell never interprets the values.
struct ModuleExtras {
  float   tempo  = 0.f;        // tapped tempo, module's own unit; 0 = none, the knob sets it
  float   aux    = 0.f;        // module's own (not watched for autosave)
  int16_t sel[2] = {0, 0};     // stepped selectors that depend on how the knob got there
};

class Module {
 public:
  virtual ~Module() {}

  // One-time setup. sr = audio sample rate (Hz).
  virtual void Init(float sr) = 0;

  // Mode transitions (SW3). Default no-op; override to reset/seed state.
  virtual void Activate() {}
  virtual void Deactivate() {}

  // Control-rate hook (main loop). `cs` is already Tick()'d this pass.
  virtual void Controls(const ControlSurface& cs,
                        daisy::Led& led1, daisy::Led& led2) = 0;

  // Presets: read / put back the extras. RestoreExtras runs right before
  // Controls() after a preset load, and once at power-up; not on a mode switch.
  // `knobs` = the 6 stored raw knob values that Controls() will read next: seed
  // knob-move detectors with them. Must also drop a half-finished tap chain.
  virtual ModuleExtras ReadExtras() const { return ModuleExtras{}; }
  virtual void RestoreExtras(const ModuleExtras& x, const float* knobs) { (void)x; (void)knobs; }

  // Audio-rate hook. `in` = mono input block, `wet` = mono wet output block to
  // fill (size samples). The shell mixes wet against dry via K6 — unless the
  // module OwnsOutput() (below), in which case `wet` is taken as the final out.
  virtual void Process(const float* in, float* wet, size_t size) = 0;

  // Optional pre-effect on the INPUT ("a pedal in front"): the shell applies it
  // to the input block BEFORE both Process() and its own dry path, so dry and
  // send are both processed. Default: none. In bypass the module must leave
  // `buf` untouched (the clean-bypass guarantee below relies on it).
  virtual void PreProcess(float* buf, size_t size) { (void)buf; (void)size; }

  // If true, the module has already routed the dry itself (e.g. looper volume +
  // dry bypass) and fills `wet` with the FINAL output; the shell outputs it
  // directly and skips the K6 crossfade. Default false = shell does the mix.
  virtual bool OwnsOutput() const { return false; }

  // If true, the module is bypassed: the shell must pass the CLEAN signal fully
  // UNTOUCHED (dry gain forced to unity, ignoring the K6 mix) — there is no
  // hardware bypass on this pedal, so this is the only guarantee that the clean
  // path is never attenuated/processed in bypass. Wet (any ringing trail) is
  // still mixed as usual. Only consulted when OwnsOutput() is false.
  virtual bool Bypassed() const { return false; }

  // A shell that keeps one bypass state across its modules sets it here, before
  // Controls(); the module does what its own FS2 tap does (no-op if already so).
  // Default: the module has no bypass of its own.
  virtual void SetBypass(bool bypassed) { (void)bypassed; }

  // Input sensitivity: the module's detection thresholds are multiplied by `t`
  // (1 = as tuned, below 1 = reacts to softer playing). Detection only, never
  // the volume. Main loop; one float store, read by the audio thread.
  virtual void SetDetect(float t) { (void)t; }

  // How far the input is from this module's detection threshold right now:
  // 1 = reached. Below 0 = the module detects nothing in its present setting.
  // Main loop; only for the editor's meter.
  virtual float DetectLevel() const { return -1.f; }
};
