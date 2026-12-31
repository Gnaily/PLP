/**
 * link: Module system -> Classy program.
 * 1. Rename every ClassName to Module.Class.
 * 2. Strip module/import forms and splice classes and body into a Classy Program.
 *
 * Name resolution: imports apply in order (later shadows earlier), then the local
 * class shadows all imports; the body sees only the system imports.
 *
 * Precondition: system passed validity checks. Result is well-formed and valid:
 * fully qualified class names cannot collide.
 */
#if !defined(L3_MODULE_LINKER_H)
#define L3_MODULE_LINKER_H

#include "classy/include/ast/Ast.h"
#include "module/include/ast/ModuleSystem.h"

namespace l3::module {

l3::classy::Program link(const ModuleSystem& system);

}

#endif
