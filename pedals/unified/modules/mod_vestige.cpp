// vestige: ../../chronotron3/modules/vestige.h, unchanged, in its own namespace (see ../constants.h).
#include "../prelude.h"

namespace mod_vestige {
#include "../../chronotron3/constants.h"
#include "../../chronotron3/modules/vestige.h"
}  // namespace mod_vestige

UNIFIED_CHECK_BUDGET(sizeof(mod_vestige::Vestige), kBudget[MOD_VESTIGE]);
static Module* Create(void* mem) { return new (mem) mod_vestige::Vestige(); }
extern const ModuleInfo kVestigeInfo = { "vestige", sizeof(mod_vestige::Vestige), Create, true, 0, nullptr, nullptr };
