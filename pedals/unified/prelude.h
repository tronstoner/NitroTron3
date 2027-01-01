#pragma once
//
// Everything a module wrapper must include in the GLOBAL namespace before it
// opens the module's own: system headers, daisy, the shared control surface and
// the Module interface. The later #includes of these inside the namespace are
// then no-ops.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <inttypes.h>
#include <math.h>
#include <new>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "daisy.h"
#include "daisysp.h"
#include "hothouse.h"
#include "control_surface.h"   // src/core/io
#include "knob_map.h"          // src/core/util
#include "module.h"
#include "registry.h"
