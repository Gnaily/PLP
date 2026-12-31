#include "type/include/semantics/Erase.h"

#include <utility>
#include <vector>

#include "module/include/ast/AstCopy.h"

namespace l3::type {
namespace {

/* copyAst returns NodePtr while Module stores unique_ptr<Class>; the copied node is guaranteed CLASS here. */
std::unique_ptr<l3::classy::Class> copyClass(const l3::classy::Class& cls) {
  l3::classy::NodePtr node = l3::module::copyAst(cls);
  return std::unique_ptr<l3::classy::Class>(static_cast<l3::classy::Class*>(node.release()));
}

}

l3::module::ModuleSystem eraseTypes(const TypedSystem& system) {
  std::vector<l3::module::Module> modules;
  modules.reserve(system.modules().size());
  for (const TypedModule& module : system.modules()) {
    modules.push_back(l3::module::Module(module.moduleName(), module.importSpecs(),
                                      copyClass(module.classDefinition())));
  }

  return l3::module::ModuleSystem(std::move(modules), system.importSpecs(),
      l3::module::copyAsts(system.declarations()),
      l3::module::copyAsts(system.statements()),
      l3::module::copyAst(*system.expression()));
}

}
