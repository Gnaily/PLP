/**
 * Type erasure: Mixed AST -> Module AST.
 *
 * Rewrites tmodule to module and timport to import, dropping Shapes; class and body are
 * copied unchanged. The result reuses Module linking and the Classy CESK machine.
 * Validity checks and name resolution are left to the Module layer.
 * Precondition: system already passed parsing and validity checks.
 */
#if !defined(L3_MIXED_ERASE_H)
#define L3_MIXED_ERASE_H

#include "mixed/include/ast/MixedSystem.h"
#include "module/include/ast/ModuleSystem.h"

namespace l3::mixed {

l3::module::ModuleSystem eraseTypes(const MixedSystem& system);

}

#endif
