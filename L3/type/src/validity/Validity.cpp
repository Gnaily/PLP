#include "type/include/validity/Validity.h"

#include <set>
#include <string>

#include "classy/include/validity/Validity.h"
#include "type/include/ast/Type.h"

namespace l3::type {
namespace {

void checkShape(const TypedModule& module, const Shape& shape) {
  const std::string place = "module " + module.moduleName() + " Shape";

  std::set<std::string> names;
  for (const FieldType& field : shape.fieldTypes()) {
    if (!names.insert(field.name).second) {
      throw l3::classy::DuplicateNameError(place + ": field " + field.name + " is declared twice");
    }
  }

  names.clear();
  for (const MethodType& method : shape.methodTypes()) {
    if (!names.insert(method.name).second) {
      throw l3::classy::DuplicateNameError(place + ": method " + method.name + " is declared twice");
    }
  }
}

}

void checkShapes(const TypedSystem& system) {
  for (const TypedModule& module : system.modules()) {
    checkShape(module, *module.shapeOfExportedClass());
  }
}

}
