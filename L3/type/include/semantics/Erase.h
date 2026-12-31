/**
 * Type erasure: Types AST -> Module AST.
 *
 * Rewrites tmodule to module and drops the trailing Shape; class and body are copied
 * unchanged. Validity checks and name resolution are left to the Module layer.
 * Precondition: system already passed parsing and validity checks.
 */
#if !defined(L3_TYPE_ERASE_H)
#define L3_TYPE_ERASE_H

#include "module/include/ast/ModuleSystem.h"
#include "type/include/ast/TypedSystem.h"

namespace l3::type {

l3::module::ModuleSystem eraseTypes(const TypedSystem& system);

}

#endif
