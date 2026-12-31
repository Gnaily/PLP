/**
 * TypedModule ::= (tmodule ModuleName Import* Class Shape)
 *
 * Only `tmodule` and the trailing Shape differ from Module. The Shape asserts the
 * class's instance type; the class itself stays a Classy Class node. Erasure only
 * drops the Shape. Data only.
 */
#if !defined(L3_TYPE_TYPED_MODULE_H)
#define L3_TYPE_TYPED_MODULE_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "module/include/ast/Import.h"
#include "type/include/ast/Type.h"

namespace l3::type {

class TypedModule {
public:
  TypedModule(std::string moduleName, std::vector<l3::module::Import> imports,
              std::unique_ptr<l3::classy::Class> cls, std::shared_ptr<const Shape> shape)
      : name(std::move(moduleName)),
        specs(std::move(imports)),
        cls(std::move(cls)),
        declaredShape(std::move(shape)) {}

  const std::string& moduleName() const { return name; }
  const std::vector<l3::module::Import>& importSpecs() const { return specs; }
  const l3::classy::Class& classDefinition() const { return *cls; }

  /* Declared type of instances of this class. */
  const std::shared_ptr<const Shape>& shapeOfExportedClass() const { return declaredShape; }

private:
  std::string name;
  std::vector<l3::module::Import> specs;
  std::unique_ptr<l3::classy::Class> cls;
  std::shared_ptr<const Shape> declaredShape;
};

}

#endif
