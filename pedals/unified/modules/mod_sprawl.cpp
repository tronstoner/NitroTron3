// sprawl: ../../chronotron3/modules/sprawl.h, unchanged, in its own namespace (see ../constants.h).
#include "../prelude.h"

namespace mod_sprawl {
#include "../../chronotron3/constants.h"
#include "../../chronotron3/modules/sprawl.h"
}  // namespace mod_sprawl

UNIFIED_CHECK_BUDGET(sizeof(mod_sprawl::Sprawl), kBudget[MOD_SPRAWL]);
static Module* Create(void* mem) { return new (mem) mod_sprawl::Sprawl(); }
extern const ModuleInfo kSprawlInfo = { "sprawl", sizeof(mod_sprawl::Sprawl), Create, true, 0, nullptr, nullptr };
