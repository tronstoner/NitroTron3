#pragma once
//
// NitroTron3m — bundle constants.
//
// All NitroTron3 tuning comes from the shipping pedal's own constants file, so
// there is ONE source of truth: the carved modules, the shared blocks (which
// `#include "constants.h"` and resolve to this file through -Ipedals/nitrotron3m)
// and the preset system read exactly the values pedals/nitrotron3 ships with,
// including the INSTRUMENT=guitar profile. Only shell-wide values of this
// prototype live below.

#include "../nitrotron3/constants.h"

// Audio (same as the shipping pedal: main.cpp hw.SetAudioBlockSize(48), 48 kHz).
static constexpr int   NT3M_BLOCK_SIZE = 48;

// Mode slots (SW3 / the recalled preset's mode field): 0 = A, 1 = B, 2 = C.
enum Nt3mMode {
  NT3M_MODE_A     = 0,   // bordun
  NT3M_MODE_B     = 1,   // sprawl, or armitage / explorer (NT3M_SLOT_B=...)
  NT3M_MODE_C     = 2,   // schism
  NT3M_MODE_COUNT = 3
};

// K6 dry/wet smoothing for modules that do NOT own their output (armitage, explorer):
// the NitroLab shell's law (pedals/nitrolab/constants.h NL_MIX_SMOOTH).
static constexpr float NT3M_MIX_SMOOTH = 0.002f;

// CPU clock: 480 MHz on silicon revision V (the NitroLab / ChronoTron3 boost,
// gated on the chip revision at boot); false = 400 MHz like shipping NitroTron3.
constexpr bool NT3M_CPU_BOOST = true;

// Diagnostics build: `make PEDAL=nitrotron3m DIAG=1` (the root Makefile defines
// CT3_DIAG_BUILD for every pedal). DIAG adds a USB-serial CPU heartbeat every
// NT3M_DIAG_HB_MS; the default build has none of it (dead-code eliminated).
#ifdef CT3_DIAG_BUILD
constexpr bool NT3M_DIAG = true;
#else
constexpr bool NT3M_DIAG = false;
#endif
static constexpr uint32_t NT3M_DIAG_HB_MS = 2000;

// armitage / explorer (pedals/nitrolab/modules/, included directly) gate their
// "note this setting" lines on NL_DIAG; their printer lives in the NitroLab
// shell, so they stay off here in every build.
constexpr bool NL_DIAG = false;

// ---------------------------------------------------------------------------
// Schism (Mode C) SW1 MID = PLL (2026-12-08). Replaces the shipping SW1 MID
// (K4 CCW POG / noon clean / CW bit-flip + fuzz) in THIS build only;
// pedals/nitrotron3 is untouched. NT3M_SCHISM_MID_LEGACY 1 = the shipping
// SW1 MID again (the bit-exact A/B gate, tools/host/run.sh, builds that).
#ifndef NT3M_SCHISM_MID_LEGACY
#define NT3M_SCHISM_MID_LEGACY 0
#endif
// Ported from ChronoTron3 mnemonic SW2 DOWN (pedals/chronotron3/modules/
// mnemonic_constants.h, MNEM_PLL_* SET 1, as of d495a77): the same Pll4046
// (src/core/blocks/pll.h), front end, gate, playing-proportional level, clean
// under the PLL and dynamics -> loop filter. Mnemonic's 15 K3 zones minus its
// 1-based zones 2 and 14: those differed from their neighbours (3, 13) only by
// the tempo-synced tremolo, which needs mnemonic's delay tempo (Schism has
// none); the tremolo of zones 1 and 15 is dropped too. K4 = 13 equal stepped
// zones, no clean noon (clean = K6). Not in the PLL path: mnemonic's
// MNEM_PLL_OUT_TRIM (its delay-loop level) -> SCH_PLL_TRIM below.
constexpr int   SCH_PLL_ZONES = 13;
//  zone (1-based): 1 CLASH lazy · 2 PC2@5 · 3 SPIKES lazy · 4 CLASH frantic ·
//  5 SPIKES frantic · 6 x5@2k · 7 x2@2k · 8 x3/2 fifth @2k · 9 x4@2k ·
//  10 CLASH x2 lazy · 11 x7@2k · 12 x3@2k · 13 x8@2k
constexpr int   SCH_PLL_FB_DIV[SCH_PLL_ZONES]  = {1, 1, 1, 1, 1, 5, 2, 3, 4, 2, 7, 3, 8};
constexpr int   SCH_PLL_OUT_DIV[SCH_PLL_ZONES] = {1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1};
constexpr bool  SCH_PLL_PC2[SCH_PLL_ZONES]     = {true, true, true, true, true, false, false, false, false, true, false, false, false};
constexpr float SCH_PLL_ZONE_LF_HZ[SCH_PLL_ZONES] = {5.f, 5.f, 5.f, 200.f, 200.f, 2000.f, 2000.f, 2000.f, 2000.f, 5.f, 2000.f, 2000.f, 2000.f};
constexpr int   SCH_PLL_OUT_KIND[SCH_PLL_ZONES] = {1, 0, 2, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0};   // 0 VCO square, 1 CLASH, 2 SPIKES
constexpr float SCH_PLL_VCO_MIN_HZ    = 30.f;     // = MNEM_PLL_VCO_MIN_HZ
constexpr float SCH_PLL_VCO_CENTRE_HZ = 200.f;    // = MNEM_PLL_VCO_CENTRE_HZ
constexpr float SCH_PLL_VCO_MAX_HZ    = 4000.f;   // = MNEM_PLL_VCO_MAX_HZ
constexpr float SCH_PLL_TRAP_GAIN     = 3.f;      // = MNEM_PLL_TRAP_GAIN (no triangle zone; kept as mnemonic sets it)
constexpr bool  SCH_PLL_FRONT_END     = true;     // = MNEM_PLL_FRONT_END
constexpr float SCH_PLL_FE_HP_HZ      = 34.f;     // = MNEM_PLL_FE_HP_HZ
constexpr float SCH_PLL_FE_LP_HZ      = 232.f;    // = MNEM_PLL_FE_LP_HZ
constexpr float SCH_PLL_FE_LP_Q       = 0.6f;     // = MNEM_PLL_FE_LP_Q
constexpr float SCH_PLL_OUT_HP_HZ     = 10.f;     // = MNEM_PLL_OUT_HP_HZ
constexpr float SCH_PLL_LEVEL         = 0.1f;     // = MNEM_PLL_LEVEL
constexpr float SCH_PLL_GATE_THR      = 0.003f;   // = MNEM_PLL_GATE_THR
constexpr float SCH_PLL_GATE_ATK_MS   = 2.f;      // = MNEM_PLL_GATE_ATK_MS
constexpr float SCH_PLL_GATE_REL_MS   = 30.f;     // = MNEM_PLL_GATE_REL_MS
constexpr float SCH_PLL_CLEAN_MIX     = 1.5f;     // = MNEM_PLL_CLEAN_MIX (clean under the PLL: it adds to the note)
constexpr float SCH_PLL_DYN_DB_LO     = -50.f;    // = MNEM_PLL_DYN_DB_LO
constexpr float SCH_PLL_DYN_DB_HI     = -20.f;    // = MNEM_PLL_DYN_DB_HI
constexpr float SCH_PLL_DYN_REF       = 0.01f;    // = MNEM_PLL_DYN_REF
constexpr float SCH_PLL_DYN_LF_OCT    = 2.f;      // = MNEM_PLL_DYN_LF_OCT
// Fixed level trim on the stage output: the PLL ~ the level of Schism's
// other drive stages (2026-12-08, builder: match the distortion modes, not
// clean). Host-measured on the whole Schism chain (K1 .7, K2 .3, K3 / K5 noon,
// K6 full wet, A/B harness's Karplus-Strong bass performance), mean over the
// 13 zones vs the mean of the shipping SW1 UP + MID K4 positions (noon
// excluded): Moog -16.0 vs -17.0 dB, Grendel -19.3 vs -17.6, Phaser -21.1 vs
// -21.3. Zone spread ~6 dB (7 = x2 quietest, then 9 = x4, 13 = x8).
// (0.134 = the clean level, ~8 dB too quiet; mnemonic's MNEM_PLL_OUT_TRIM 0.15.)
constexpr float SCH_PLL_TRIM          = 0.34f;
// Per-zone level (x SCH_PLL_TRIM), 2026-12-08: evens out the ~6 dB zone
// spread. Each = the zone's mean offset (over Moog / Grendel / Phaser) from the
// old drive modes' level, same host measurement as above.
constexpr float SCH_PLL_ZONE_GAIN[SCH_PLL_ZONES] = {0.829f, 0.902f, 0.955f, 0.905f, 0.981f, 1.059f, 1.543f, 0.930f, 1.283f, 0.832f, 1.109f, 1.000f, 1.135f};
