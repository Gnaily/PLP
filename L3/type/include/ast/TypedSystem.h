/**
 * TypedSystem ::= (TypedModule* Import* Declaration* Statement* Expression)
 *
 * Same shape as Module's System except for the typed modules; body fields are
 * flattened so erasure can rebuild a ModuleSystem directly. Data only.
 */
#if !defined(L3_TYPE_TYPED_SYSTEM_H)
#define L3_TYPE_TYPED_SYSTEM_H

#include <memory>
#include <utility>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "module/include/ast/Import.h"
#include "type/include/ast/TypedModule.h"

namespace l3::type {

class TypedSystem {
public:
  TypedSystem(std::vector<TypedModule> modules, std::vector<l3::module::Import> imports,
              std::vector<l3::classy::NodePtr> declarations, std::vector<l3::classy::NodePtr> statements,
              l3::classy::NodePtr expression)
      : mods(std::move(modules)),
        specs(std::move(imports)),
        decls(std::move(declarations)),
        stmts(std::move(statements)),
        expr(std::move(expression)) {}

  const std::vector<TypedModule>& modules() const { return mods; }
  const std::vector<l3::module::Import>& importSpecs() const { return specs; }
  const std::vector<l3::classy::NodePtr>& declarations() const { return decls; }
  const std::vector<l3::classy::NodePtr>& statements() const { return stmts; }
  const l3::classy::NodePtr& expression() const { return expr; }

private:
  std::vector<TypedModule> mods;
  std::vector<l3::module::Import> specs;
  std::vector<l3::classy::NodePtr> decls;
  std::vector<l3::classy::NodePtr> stmts;
  l3::classy::NodePtr expr;
};

}

#endif
