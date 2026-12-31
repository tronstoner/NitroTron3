// Bordun + Schism: pedals/nitrotron3m/modules, unchanged. Compiled twice, by
// mod_nt3_bass.cpp and mod_nt3_guitar.cpp, which set
//   NT3_NS                    the namespace
//   NT3_INFO(name)            the ModuleInfo symbol for `name`
//   NT3_INSTRUMENT_GUITAR     (guitar only) the profile in nitrotron3/constants.h
// One namespace for both modules: they share the envelope follower and tracker.
#include "../prelude.h"

namespace NT3_NS {
#include "../../nitrotron3m/constants.h"
#include "../../nitrotron3m/nt3_shared.h"
#include "../../nitrotron3m/modules/bordun.h"
#include "../../nitrotron3m/modules/schism.h"

static NT3Shared* shared = nullptr;
static void SharedCreate(void* mem, float sr) {   // as nitrotron3m/main.cpp
  shared = new (mem) NT3Shared();
  shared->env.Init(sr);
  shared->env.SetCutoff(ENV_LP_CUTOFF_HZ);
  shared->tracker.Init(sr);
}
static void SharedUpdate() { shared->tracker.Update(); }

static Module* CreateBordun(void* mem) { Bordun* m = new (mem) Bordun(); m->Attach(shared); return m; }
static Module* CreateSchism(void* mem) { Schism* m = new (mem) Schism(); m->Attach(shared); return m; }
UNIFIED_CHECK_BUDGET(sizeof(Bordun), kBudget[MOD_BORDUN]);
UNIFIED_CHECK_BUDGET(sizeof(Schism), kBudget[MOD_SCHISM]);
UNIFIED_CHECK_BUDGET(sizeof(NT3Shared), kSharedBudget);
}  // namespace NT3_NS

extern const ModuleInfo NT3_INFO(Bordun) = { "bordun", sizeof(NT3_NS::Bordun), NT3_NS::CreateBordun, false,
    sizeof(NT3_NS::NT3Shared), NT3_NS::SharedCreate, NT3_NS::SharedUpdate };
extern const ModuleInfo NT3_INFO(Schism) = { "schism", sizeof(NT3_NS::Schism), NT3_NS::CreateSchism, false,
    sizeof(NT3_NS::NT3Shared), NT3_NS::SharedCreate, NT3_NS::SharedUpdate };
