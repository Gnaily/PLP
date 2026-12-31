#include "mixed/include/semantics/Erase.h"

#include <utility>
#include <vector>

#include "module/include/ast/AstCopy.h"

namespace l3::mixed {
namespace {

/* copyAst returns NodePtr while Module stores unique_ptr<Class>; the copied node is guaranteed CLASS here. */
std::unique_ptr<l3::classy::Class> copyClass(const l3::classy::Class& cls) {
  l3::classy::NodePtr node = l3::module::copyAst(cls);
  return std::unique_ptr<l3::classy::Class>(static_cast<l3::classy::Class*>(node.release()));
}

/* timport becomes import: keep the module name, drop the Shape. */
std::vector<l3::module::Import> eraseImports(const std::vector<MixedImport>& specs) {
  std::vector<l3::module::Import> imports;
  imports.reserve(specs.size());
  for (const MixedImport& spec : specs) {
    imports.emplace_back(spec.moduleName());
  }
  return imports;
}

}

l3::module::ModuleSystem eraseTypes(const MixedSystem& system) {
  std::vector<l3::module::Module> modules;
  modules.reserve(system.modules().size());
  for (const MixedModule& module : system.modules()) {
    modules.emplace_back(module.moduleName(), eraseImports(module.importSpecs()),
        copyClass(module.classDefinition()));
  }

  return l3::module::ModuleSystem(std::move(modules), eraseImports(system.importSpecs()),
      l3::module::copyAsts(system.declarations()),
      l3::module::copyAsts(system.statements()),
      l3::module::copyAst(*system.expression()));
}

}
