#include "prelude.h"

const ModuleInfo* const kModules[MOD_COUNT][INST_COUNT] = {
  { &kBordunBassInfo, &kBordunGuitarInfo },
  { &kSprawlInfo,     &kSprawlInfo },
  { &kSchismBassInfo, &kSchismGuitarInfo },
  { &kArmitageInfo,   &kArmitageInfo },
  { &kMnemonicInfo,   &kMnemonicInfo },
  { &kVestigeInfo,    &kVestigeInfo },
};
