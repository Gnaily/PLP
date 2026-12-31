#include "mixed/include/validity/Validity.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "classy/include/validity/Validity.h"
#include "mixed/include/ast/Type.h"

namespace l3::mixed {
namespace {

using ShapePtr = std::shared_ptr<const Shape>;

void checkShape(const Shape& shape, const std::string& place);

void checkType(const Type& type, const std::string& place) {
  if (type.isUnion()) {
    checkType(type.leftBranch(), place + " union branch");
    checkType(type.rightBranch(), place + " union branch");
    return;
  }
  if (type.isShape()) {
    checkShape(type.shape(), place + " Shape");
  }
}

/* Field and method names must be distinct within a Shape, including nested Shapes and union branches. */
void checkShape(const Shape& shape, const std::string& place) {
  std::set<std::string> names;
  for (const FieldType& field : shape.fieldTypes()) {
    if (!names.insert(field.name).second) {
      throw l3::classy::DuplicateNameError(place + ": field " + field.name + " is declared twice");
    }
    checkType(field.type, place + " field " + field.name);
  }

  names.clear();
  for (const MethodType& method : shape.methodTypes()) {
    if (!names.insert(method.name).second) {
      throw l3::classy::DuplicateNameError(place + ": method " + method.name + " is declared twice");
    }
    for (const Type& param : method.params) {
      checkType(param, place + " method " + method.name);
    }
    checkType(method.ret, place + " method " + method.name);
  }
}

/* Apply the three import structure rules to one import list (module or system body). */
void checkImports(const std::string& place, const std::vector<MixedImport>& specs,
                  const std::map<std::string, bool>& typedModules) {
  std::map<std::string, ShapePtr> typedShapes;
  for (const MixedImport& spec : specs) {
    const auto found = typedModules.find(spec.moduleName());
    /* Missing-module errors are reported by l3::module::checkSystem; skip them here. */
    if (found == typedModules.end()) {
      continue;
    }

    if (!found->second) {  // Imported module is untyped.
      if (!spec.hasShape()) {
        throw BadImportError(place + ": untyped module " + spec.moduleName() +
            " must use timport with a Shape");
      }
      const auto previous = typedShapes.find(spec.moduleName());
      if (previous != typedShapes.end() && !equalShapes(*previous->second, *spec.shape())) {
        throw BadImportError(place + ": module " + spec.moduleName() +
            " is timported with two different Shapes");
      }
      /* A timport Shape must also satisfy the Shape duplicate-name rules. */
      checkShape(*spec.shape(), place + " on " + spec.moduleName() + " timport Shape");
      typedShapes[spec.moduleName()] = spec.shape();
      continue;
    }

    if (spec.hasShape()) {
      throw BadImportError(place + ": timport must target an untyped module, but " + spec.moduleName() +
          " is a typed module");
    }
  }
}

}

void checkMixedValidity(const MixedSystem& system) {
  std::map<std::string, bool> typedModules;
  for (const MixedModule& module : system.modules()) {
    typedModules[module.moduleName()] = module.isTyped();
  }

  for (const MixedModule& module : system.modules()) {
    /* Rules apply only to typed code; untyped module imports follow Module rules. */
    if (!module.isTyped()) {
      continue;
    }
    checkImports("module " + module.moduleName(), module.importSpecs(), typedModules);
    checkShape(*module.shapeOfExportedClass(), "module " + module.moduleName() + " Shape");
  }

  /* System body is typed code, so its imports follow the mixed rules. */
  checkImports("system body", system.importSpecs(), typedModules);
}

}
