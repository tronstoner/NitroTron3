#pragma once
//
// Unified pedal: deliberately EMPTY.
//
// The shared blocks (src/core/blocks) and the modules `#include "constants.h"`
// and resolve here through -Ipedals/unified. Each module wrapper
// (modules/mod_*.cpp) includes its source pedal's own constants file first,
// inside the module's namespace, so every module and every copy of a block sees
// exactly the values of the pedal it comes from. Shell values: unified.h.
