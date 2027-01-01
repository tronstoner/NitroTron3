# Project Name
TARGET = NitroTron3

# Uncomment to use LGPL (like ReverbSc, etc.)
#USE_DAISYSP_LGPL=1

# Sources and Hothouse header files
CPP_SOURCES = pedals/$(PEDAL)/main.cpp lib/HothouseExamples/src/hothouse.cpp
C_INCLUDES = -Ipedals/$(PEDAL) -Isrc/core/blocks -Isrc/core/util -Isrc/core/io -Ilib/HothouseExamples/src

# Library Locations
LIBDAISY_DIR = lib/HothouseExamples/libDaisy
DAISYSP_DIR = lib/HothouseExamples/DaisySP

# Pedal selection: default = nitrotron3. `make PEDAL=<name>` builds
# pedals/<name>/main.cpp against the shared core/ library.
PEDAL ?= nitrotron3

# Instrument voicing: default = bass. `make INSTRUMENT=guitar` retunes the
# pitch tracker + frequency voicing constants for electric guitar (see the
# "Instrument profile" block in pedals/<pedal>/constants.h). Make does not track
# -D define changes or a switch of PEDAL source, so a stamp file records the
# PEDAL+INSTRUMENT+DIAG profile of the objects in build/; on mismatch the build dir
# is dropped at parse time (deterministic, safe under -j — a rule-based stamp
# races on make 3.81) and everything recompiles. No manual `make clean` needed.
INSTRUMENT ?= bass
ifeq ($(INSTRUMENT),guitar)
C_DEFS += -DNT3_INSTRUMENT_GUITAR
endif

# Diagnostics build: `make PEDAL=chronotron3 DIAG=1` compiles the opt-in
# instrumentation (USB-serial heartbeat / fault dump, the sprawl non-finite
# guard and its LED2 fault strobe). Default 0 = zero runtime cost: the gates are
# `if (CT3_DIAG)` on a constexpr false, so the code is dead-code eliminated.
# DIAG is part of BUILD_PROFILE below so toggling it forces the full rebuild.
DIAG ?= 0
ifeq ($(DIAG),1)
C_DEFS += -DCT3_DIAG_BUILD
# Live constants (src/core/util/tunable.h): TUNABLE(...) constants become RAM
# variables the diag link can list / set (firmware DIAG builds only; host builds
# never define it, so their constants stay constexpr).
C_DEFS += -DLIVE_TUNABLES
endif
BUILD_PROFILE := $(PEDAL)-$(INSTRUMENT)-diag$(DIAG)

# DIAG builds only: the git short hash (+ "-dirty" when tracked files differ
# from HEAD; untracked files are ignored) and the build time, for the BUILD line
# a DIAG pedal prints when the host sends `?` (src/core/io/diag_link.h, read by
# tools/diag/log.py). The hash is part of BUILD_PROFILE, so a new commit (or
# clean<->dirty) forces the full rebuild and the line can never be stale; the
# time is NOT (it would rebuild every call) - it is the time main.o was compiled.
# Non-DIAG builds get neither define and keep their profile string.
ifeq ($(DIAG),1)
DIAG_GIT := $(strip $(shell git rev-parse --short HEAD 2>/dev/null || echo nogit))$(shell git diff --quiet HEAD -- 2>/dev/null || echo -dirty)
DIAG_TIME := $(shell date '+%Y-%m-%dT%H:%M')
C_DEFS += -DDIAG_GIT_HASH='"$(DIAG_GIT)"' -DDIAG_BUILD_TIME='"$(DIAG_TIME)"'
BUILD_PROFILE := $(BUILD_PROFILE)-$(DIAG_GIT)
endif

# NitroTron3m (PEDAL=nitrotron3m) slot-B module (SW3 MID): `NT3M_SLOT_B=explorer` (default since
# 2026-12-08: pedals/nitrolab/modules/explorer.h, the current Armitage model), `NT3M_SLOT_B=sprawl`
# (NitroTron3 Mode B) or `NT3M_SLOT_B=armitage` (pedals/nitrolab/modules/armitage.h, old).
# Part of BUILD_PROFILE for that pedal only, so switching it forces the full
# rebuild; other pedals' profile string is unchanged.
NT3M_SLOT_B ?= explorer
ifeq ($(PEDAL),nitrotron3m)
ifeq ($(NT3M_SLOT_B),armitage)
C_DEFS += -DNT3M_SLOT_B_ARMITAGE
else ifeq ($(NT3M_SLOT_B),explorer)
C_DEFS += -DNT3M_SLOT_B_EXPLORER
else ifneq ($(NT3M_SLOT_B),sprawl)
$(error NT3M_SLOT_B must be sprawl, armitage or explorer (got '$(NT3M_SLOT_B)'))
endif
BUILD_PROFILE := $(BUILD_PROFILE)-b$(NT3M_SLOT_B)
endif
# Unified pedal (PEDAL=unified): one source file per module. The modules on SW3
# and bass / guitar are stored on the pedal; SLOTS=a,b,c (UP,MIDDLE,DOWN) and an
# INSTRUMENT= on the command line force them for this build. PROBE=1 = serial
# line with CPU load and free stack, modules compiled as without it.
SLOTS ?=
PROBE ?= 0
ifeq ($(PEDAL),unified)
LDSCRIPT = pedals/unified/unified.lds
CPP_SOURCES += pedals/unified/registry.cpp $(wildcard pedals/unified/modules/*.cpp)
ifneq ($(SLOTS),)
C_DEFS += -DUNIFIED_SLOTS='"$(SLOTS)"'
endif
ifeq ($(origin INSTRUMENT),command line)
C_DEFS += -DUNIFIED_INST=INST_$(if $(filter guitar,$(INSTRUMENT)),GUITAR,BASS)
endif
BUILD_PROFILE := $(BUILD_PROFILE)-$(SLOTS)-$(if $(filter command,$(firstword $(origin INSTRUMENT))),forced,stored)-probe$(PROBE)
ifeq ($(PROBE),1)
C_DEFS += -DUNIFIED_PROBE -DDIAG_GIT_HASH='"$(shell git rev-parse --short HEAD)"'
endif
endif
PROFILE_STAMP := build/.buildprofile
# The manuals need no firmware: they leave build/ alone.
ifneq ($(filter-out manual manual-v1,$(or $(MAKECMDGOALS),all)),)
LAST_PROFILE := $(strip $(shell cat $(PROFILE_STAMP) 2>/dev/null))
ifneq ($(LAST_PROFILE),$(BUILD_PROFILE))
ifneq ($(LAST_PROFILE),)
$(info Build profile changed ($(LAST_PROFILE) -> $(BUILD_PROFILE)) - full rebuild)
endif
_ := $(shell rm -rf build && mkdir -p build && printf '%s\n' '$(BUILD_PROFILE)' > $(PROFILE_STAMP))
endif
endif

ifeq ($(PEDAL),unified)
# What the editor shows as the installed version. Rewritten only when it changes.
$(shell mkdir -p build/version && echo '#define UNIFIED_VERSION "$(or $(VERSION),$(shell git describe --tags --always --dirty))"' > build/version/new.h && echo '#define UNIFIED_GIT "$(shell git describe --always --dirty --exclude "*")"' >> build/version/new.h && { cmp -s build/version/new.h build/version/unified_version.h || cp build/version/new.h build/version/unified_version.h; })
C_INCLUDES += -Ibuild/version
endif

# Run the app from RAM via the Daisy bootloader: internal flash (128 KB) holds
# only the bootloader; the app lives in QSPI and is copied to RAM at boot.
# One-time setup per Seed: enter DFU mode, then `make program-boot`.
# After that, `make program-dfu` flashes the app through the bootloader
# (it must also be in DFU/bootloader state to receive the app).
APP_TYPE = BOOT_SRAM

# Core location, and generic Makefile.
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
include $(SYSTEM_FILES_DIR)/Makefile

# Speed flags for OUR C++ sources only (libdaisy.a is prebuilt separately).
# Both keep floating-point results bit-identical (no -ffast-math: that would
# break the isfinite() guards and reorder FP math):
#  -fmove-loop-invariants  re-enables the RTL loop-invariant pass that libDaisy
#                          turns off with -fno-move-loop-invariants (a code-size
#                          flag inherited from avril/stmlib for 8-bit AVR, with
#                          no documented reason for the M7). Last flag wins.
#  -fno-math-errno         libm calls don't write errno (nothing reads it):
#                          sqrtf becomes a bare vsqrt, and fmodf/expf/powf calls
#                          no longer force reloads of members from memory.
# Appended with += on purpose: CPPFLAGS is a recursive variable that holds
# -MF"$(@:%.o=%.d)". A := filter-out would expand $@ to empty, and gcc would
# then read the next flag (-fno-exceptions) as the dep-file name.
CPPFLAGS += -fmove-loop-invariants -fno-math-errno

# ---------------------------------------------------------------------------
# User manual (PDF)
# ---------------------------------------------------------------------------
# Requires: pandoc + weasyprint
#   brew install pandoc weasyprint
.PHONY: manual
manual: docs/USER_MANUAL.pdf

docs/assets/pedal-mode-a.svg docs/assets/pedal-mode-b.svg docs/assets/pedal-mode-c.svg &: docs/gen_layout_svg.py
	python3 docs/gen_layout_svg.py

ICON_SVGS = docs/assets/icon-ccw.svg docs/assets/icon-cw.svg docs/assets/icon-noon.svg \
            docs/assets/icon-uni.svg docs/assets/icon-steps.svg docs/assets/icon-bipolar.svg

$(ICON_SVGS) &: docs/gen_icons.py
	python3 docs/gen_icons.py

# Manual of the unified firmware (1.0): text docs/manual/manual.md, control tables
# and pictures from the editor (app/manual.ts). Requires deno and Chrome as well.
.PHONY: manual-v1
manual-v1:
	cd app && deno task build && deno task manual
	cd docs/manual && pandoc USER_MANUAL.md --from gfm+attributes --pdf-engine=weasyprint \
	  --css=manual.css --standalone \
	  --metadata pagetitle="NitroTron3 — User Manual" -o USER_MANUAL.pdf
	@echo "Wrote docs/manual/USER_MANUAL.pdf"

docs/USER_MANUAL.pdf: docs/USER_MANUAL.md docs/manual.css \
                     docs/assets/pedal-mode-a.svg docs/assets/pedal-mode-b.svg docs/assets/pedal-mode-c.svg \
                     $(ICON_SVGS)
	pandoc $< \
	  --from gfm+attributes \
	  --pdf-engine=weasyprint \
	  --css=docs/manual.css \
	  --resource-path=docs \
	  --standalone \
	  --metadata pagetitle="NitroTron3 — User Manual" \
	  -o $@
	@echo "Wrote $@"
