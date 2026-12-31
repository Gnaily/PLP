/**
 * MixedModule ::= (tmodule ModuleName MixedImport* Class Shape)
 *               | (module ModuleName Import* Class)
 *
 * Typed and untyped modules share one type; only the trailing Shape distinguishes them
 * (a null shape means untyped). The parser guarantees untyped modules only use `import`.
 * The class stays a Classy Class node; erasure drops the Shape. Data only.
 */
#if !defined(L3_MIXED_MIXED_MODULE_H)
#define L3_MIXED_MIXED_MODULE_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "mixed/include/ast/MixedImport.h"
#include "mixed/include/ast/Type.h"

namespace l3::mixed {

class MixedModule {
public:
  /* (tmodule ...): typed module with a Shape. */
  MixedModule(std::string moduleName, std::vector<MixedImport> imports,
              std::unique_ptr<l3::classy::Class> cls, std::shared_ptr<const Shape> shape)
      : name(std::move(moduleName)),
        specs(std::move(imports)),
        cls(std::move(cls)),
        declaredShape(std::move(shape)) {}

  /* (module ...): untyped module. */
  MixedModule(std::string moduleName, std::vector<MixedImport> imports,
              std::unique_ptr<l3::classy::Class> cls)
      : name(std::move(moduleName)), specs(std::move(imports)), cls(std::move(cls)) {}

  const std::string& moduleName() const { return name; }
  const std::vector<MixedImport>& importSpecs() const { return specs; }
  const l3::classy::Class& classDefinition() const { return *cls; }

  bool isTyped() const { return declaredShape != nullptr; }

  /* Precondition: isTyped() */
  const std::shared_ptr<const Shape>& shapeOfExportedClass() const { return declaredShape; }

private:
  std::string name;
  std::vector<MixedImport> specs;
  std::unique_ptr<l3::classy::Class> cls;
  std::shared_ptr<const Shape> declaredShape;
};

}

#endif
