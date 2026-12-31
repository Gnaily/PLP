#include "mixed/include/semantics/SoundLink.h"

#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "module/include/ast/AstCopy.h"
#include "module/include/ast/Module.h"
#include "module/include/ast/ModuleSystem.h"
#include "module/include/semantics/Linker.h"

namespace l3::mixed {
namespace {

std::unique_ptr<l3::classy::Class> copyClass(const l3::classy::Class& cls) {
  l3::classy::NodePtr node = l3::module::copyAst(cls);
  return std::unique_ptr<l3::classy::Class>(static_cast<l3::classy::Class*>(node.release()));
}

/* Untyped module imports are carried over unchanged. */
std::vector<l3::module::Import> plainImports(const std::vector<MixedImport>& specs) {
  std::vector<l3::module::Import> imports;
  imports.reserve(specs.size());
  for (const MixedImport& spec : specs) {
    imports.emplace_back(spec.moduleName());
  }
  return imports;
}

/* Rewrites timports in a module (or system body) to synthesized modules plus imports. */
class Synthesizer {
public:
  /* Type of modules[i]; null means untyped module. */
  struct Product {
    std::vector<l3::module::Module> modules;
    std::vector<std::shared_ptr<const Shape>> shapes;

    void add(l3::module::Module module, std::shared_ptr<const Shape> shape) {
      modules.push_back(std::move(module));
      shapes.push_back(std::move(shape));
    }
  };

  Synthesizer(const std::map<std::string, const MixedModule*>& originals, std::set<std::string>& taken)
      : from(originals), names(taken) {}

  /* scope identifies where this timport appears (module name or "Body"); typed module Shapes are registered separately by the caller. */
  std::vector<l3::module::Import> rewrite(const std::vector<MixedImport>& specs,
      const std::string& scope) {
    std::vector<l3::module::Import> imports;
    imports.reserve(specs.size());
    for (const MixedImport& spec : specs) {
      if (!spec.hasShape()) {
        imports.emplace_back(spec.moduleName());
        continue;
      }
      const std::string synthesised = spec.moduleName() + ".into." + scope;
      imports.emplace_back(synthesised);
      if (names.count(synthesised) != 0) {  // Synthesize each (M, scope) once.
          continue;
      }

      const auto found = from.find(spec.moduleName());
      if (found == from.end()) {
        throw std::runtime_error("synthesis pass: timport refers to missing module " + spec.moduleName() + " does not exist");
      }
      const MixedModule& source = *found->second;
      product.add(l3::module::Module(synthesised, plainImports(source.importSpecs()),
                                  copyClass(source.classDefinition())),
                  spec.shape());
      names.insert(synthesised);
    }
    return imports;
  }

  Product product;

private:
  const std::map<std::string, const MixedModule*>& from;
  std::set<std::string>& names;
};

}

std::shared_ptr<const Shape> SoundProgram::typeOfClass(const std::string& qualifiedClassName) const {
  const auto found = types.find(qualifiedClassName);
  return found == types.end() ? std::shared_ptr<const Shape>{} : found->second;
}

SoundProgram soundLink(const MixedSystem& system) {
  std::map<std::string, const MixedModule*> originals;
  std::set<std::string> names;
  for (const MixedModule& module : system.modules()) {
    originals[module.moduleName()] = &module;
    names.insert(module.moduleName());
  }

  Synthesizer synthesizer(originals, names);

  /* Pass 1: original modules; typed modules' timports become imports of synthesized modules. */
  std::vector<l3::module::Import> bodyImports;
  {
    std::vector<std::vector<l3::module::Import>> rewritten;
    rewritten.reserve(system.modules().size());
    for (const MixedModule& module : system.modules()) {
      rewritten.push_back(synthesizer.rewrite(module.importSpecs(), module.moduleName()));
    }
    bodyImports = synthesizer.rewrite(system.importSpecs(), "Body");

    for (size_t i = 0; i < system.modules().size(); ++i) {
      const MixedModule& module = system.modules()[i];
      synthesizer.product.add(
          l3::module::Module(module.moduleName(), std::move(rewritten[i]),
                          copyClass(module.classDefinition())),
          module.isTyped() ? module.shapeOfExportedClass() : nullptr);
    }
  }

  /* Typed-classes pass: fully qualified class name -> Shape (names follow the linker's Module.Class rule). */
  std::map<std::string, std::shared_ptr<const Shape>> declared;
  for (size_t i = 0; i < synthesizer.product.modules.size(); ++i) {
    if (synthesizer.product.shapes[i] == nullptr) {
      continue;
    }
    const l3::module::Module& module = synthesizer.product.modules[i];
    declared[module.moduleName() + "." + module.classDefinition().className()] =
        synthesizer.product.shapes[i];
  }

  l3::module::ModuleSystem linked(std::move(synthesizer.product.modules), std::move(bodyImports),
      l3::module::copyAsts(system.declarations()),
      l3::module::copyAsts(system.statements()),
      l3::module::copyAst(*system.expression()));
  return SoundProgram(l3::module::link(linked), std::move(declared));
}

}
