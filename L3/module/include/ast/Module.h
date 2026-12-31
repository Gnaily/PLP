/**
 * Module ::= (module ModuleName Import* Class)
 *
 * The class reuses Classy's Class node unchanged. unique_ptr<Class> encodes the
 * "exactly one class" invariant in the type. No exports field: the exported name is
 * always cls->className().
 *
 * Data only.
 */
#if !defined(L3_MODULE_MODULE_H)
#define L3_MODULE_MODULE_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "module/include/ast/Import.h"

namespace l3::module {

class Module {
public:
  Module(std::string moduleName, std::vector<Import> imports,
      std::unique_ptr<l3::classy::Class> cls)
      : name(std::move(moduleName)), specs(std::move(imports)), cls(std::move(cls)) {}

  const std::string& moduleName() const { return name; }
  const std::vector<Import>& importSpecs() const { return specs; }
  const l3::classy::Class& classDefinition() const { return *cls; }

private:
  std::string name;
  std::vector<Import> specs;
  std::unique_ptr<l3::classy::Class> cls;
};

}

#endif
