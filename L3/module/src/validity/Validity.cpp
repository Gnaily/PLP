#include "module/include/validity/Validity.h"

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/validity/Validity.h"
#include "module/include/ast/AstCopy.h"

namespace l3::module {
namespace {

/* Empty stub class per visible class name; contributes the name only. skip excludes a local class shadowing an import so class names remain distinct. */
std::vector<l3::classy::NodePtr> stubsFor(const std::set<std::string>& classNames,
                                      const std::string& skip) {
  std::vector<l3::classy::NodePtr> stubs;
  for (const auto& name : classNames) {
    if (name == skip) {
      continue;
    }
    stubs.push_back(std::make_unique<l3::classy::Class>(name, std::vector<std::string>{},
                                                    std::vector<l3::classy::NodePtr>{}));
  }
  return stubs;
}

/* Wrap the module class and visible stubs in a Program; 1.0 satisfies the tail expression. */
std::unique_ptr<l3::classy::Program> programAround(const l3::classy::Class& definition,
    const std::set<std::string>& importedClassNames) {
  std::vector<l3::classy::NodePtr> classes = stubsFor(importedClassNames, definition.className());
  classes.insert(classes.begin(), copyAst(definition));

  std::vector<l3::classy::NodePtr> declarations;
  std::vector<l3::classy::NodePtr> statements;
  auto expression = std::make_unique<l3::classy::Num>(1.0);
  return std::make_unique<l3::classy::Program>(std::move(classes), std::move(declarations),
      std::move(statements), std::move(expression));
}

/* Wrap the system body and visible stubs in a Program; stubs have no members, so only the body is checked. */
std::unique_ptr<l3::classy::Program> programAround(const ModuleSystem& system,
    const std::set<std::string>& importedClassNames) {
  std::vector<l3::classy::NodePtr> classes = stubsFor(importedClassNames, "");
  return std::make_unique<l3::classy::Program>(std::move(classes), copyAsts(system.declarations()),
      copyAsts(system.statements()),
      copyAst(*system.expression()));
}

}

void checkBody(const ModuleSystem& system, const ExportMap& exported) {
  std::set<std::string> importedClassNames;
  for (const Import& spec : system.importSpecs()) {
    if (!exported.contains(spec.moduleName())) {
      throw ImportError("system body imports missing module " + spec.moduleName());
    }
    importedClassNames.insert(exported.classNameOf(spec.moduleName()));
  }

  const std::unique_ptr<l3::classy::Program> program = programAround(system, importedClassNames);
  l3::classy::checkValidity(*program);
}

void checkSystem(const ModuleSystem& system) {
  std::set<std::string> names;
  for (const Module& module : system.modules()) {
    if (!names.insert(module.moduleName()).second) {
      throw DuplicateModuleError("duplicate module name in system: " + module.moduleName());
    }
  }

  /* Recompute the prefix export map per module: O(n^2), fine for small systems. */
  for (std::size_t index = 0; index < system.modules().size(); ++index) {
    checkModule(system.modules()[index], buildExportMap(system.modules(), index));
  }

  checkBody(system, buildExportMap(system.modules()));
}

void checkModule(const Module& module, const ExportMap& earlier) {
  const std::string place = "module " + module.moduleName();

  std::set<std::string> importedClassNames;
  for (const Import& spec : module.importSpecs()) {
    if (!earlier.contains(spec.moduleName())) {
      throw ImportError(place + " imports missing module " + spec.moduleName());
    }
    importedClassNames.insert(earlier.classNameOf(spec.moduleName()));
  }

  const std::unique_ptr<l3::classy::Program> program =
      programAround(module.classDefinition(), importedClassNames);
  l3::classy::checkValidity(*program);
}

}
