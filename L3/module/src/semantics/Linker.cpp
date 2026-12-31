#include "module/include/semantics/Linker.h"

#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "module/include/ast/AstCopy.h"
#include "module/include/semantics/ExportMap.h"

namespace l3::module {
namespace {

/* Build a renamer: register imported class names in order, then local class (last wins). */
ClassRenamer renamerFor(const std::vector<Import>& specs, const ExportMap& exported,
                        const std::string& localClassName, const std::string& moduleName) {
  std::map<std::string, std::string> table;
  for (const Import& spec : specs) {
    const std::string& imported = exported.classNameOf(spec.moduleName());
    table[imported] = spec.moduleName() + "." + imported;
  }
  if (!localClassName.empty()) {
    table[localClassName] = moduleName + "." + localClassName;
  }

  return [table](const std::string& name) {
    const auto found = table.find(name);
    if (found == table.end()) {
      throw std::out_of_range("link: class name " + name + " is not visible in this lexical scope");
    }
    return found->second;
  };
}

}

l3::classy::Program link(const ModuleSystem& system) {
  const ExportMap exported = buildExportMap(system.modules());

  std::vector<l3::classy::NodePtr> classes;
  classes.reserve(system.modules().size());
  for (const Module& module : system.modules()) {
    const ClassRenamer rename =
        renamerFor(module.importSpecs(), exported, module.classDefinition().className(),
        module.moduleName());
    classes.push_back(copyAst(module.classDefinition(), rename));
  }

  const ClassRenamer bodyRename = renamerFor(system.importSpecs(), exported, "", "");
  return l3::classy::Program(std::move(classes), copyAsts(system.declarations(), bodyRename),
      copyAsts(system.statements(), bodyRename),
      copyAst(*system.expression(), bodyRename));
}

}
