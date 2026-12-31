// mnemonic: ../../chronotron3/modules/mnemonic.h, unchanged, in its own namespace (see ../constants.h).
#include "../prelude.h"

namespace mod_mnemonic {
#include "../../chronotron3/constants.h"
#include "../../chronotron3/modules/mnemonic.h"
}  // namespace mod_mnemonic

UNIFIED_CHECK_BUDGET(sizeof(mod_mnemonic::Mnemonic), kBudget[MOD_MNEMONIC]);
static Module* Create(void* mem) { return new (mem) mod_mnemonic::Mnemonic(); }
extern const ModuleInfo kMnemonicInfo = { "mnemonic", sizeof(mod_mnemonic::Mnemonic), Create, true, 0, nullptr, nullptr };
