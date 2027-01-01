// armitage: ../../nitrolab/modules/explorer.h, unchanged, in its own namespace (see ../constants.h).
#include "../prelude.h"

namespace mod_armitage {
#include "../../nitrolab/constants.h"
#include "../../nitrolab/modules/explorer.h"
}  // namespace mod_armitage

UNIFIED_CHECK_BUDGET(sizeof(mod_armitage::Explorer), kBudget[MOD_ARMITAGE]);
static Module* Create(void* mem) { return new (mem) mod_armitage::Explorer(); }
extern const ModuleInfo kArmitageInfo = { "armitage", sizeof(mod_armitage::Explorer), Create, false, 0, nullptr, nullptr };
