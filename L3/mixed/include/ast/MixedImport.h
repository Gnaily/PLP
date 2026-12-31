/**
 * MixedImport ::= (import ModuleName) | (timport ModuleName Shape)
 *
 * Both forms import the module's exported class name; timport also annotates it with a
 * Shape for the type checker. A null shape means `import`, a non-null shape means
 * `timport`. Whether a timport targets an untyped module is checked by validity.
 *
 * Data only.
 */
#if !defined(L3_MIXED_MIXED_IMPORT_H)
#define L3_MIXED_MIXED_IMPORT_H

#include <memory>
#include <string>
#include <utility>

#include "mixed/include/ast/Type.h"

namespace l3::mixed {

class MixedImport {
public:
  /* (import ModuleName) */
  explicit MixedImport(std::string moduleName) : name(std::move(moduleName)) {}

  /* (timport ModuleName Shape) */
  MixedImport(std::string moduleName, std::shared_ptr<const Shape> shape)
      : name(std::move(moduleName)), givenShape(std::move(shape)) {}

  const std::string& moduleName() const { return name; }

  /* True for timport. */
  bool hasShape() const { return givenShape != nullptr; }

  /* Precondition: hasShape() */
  const std::shared_ptr<const Shape>& shape() const { return givenShape; }

private:
  std::string name;
  std::shared_ptr<const Shape> givenShape;
};

}

#endif
