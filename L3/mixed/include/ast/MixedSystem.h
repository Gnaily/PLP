/**
 * MixedSystem ::= (MixedModule* MixedImport* Declaration* Statement* Expression)
 *
 * Same shape as TypedSystem except the import section uses MixedImport (timport
 * allowed). The body is typed code and may also use timport. Name and import checks
 * belong to validity. Data only.
 */
#if !defined(L3_MIXED_MIXED_SYSTEM_H)
#define L3_MIXED_MIXED_SYSTEM_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "mixed/include/ast/MixedModule.h"

namespace l3::mixed {

class MixedSystem {
public:
  MixedSystem(std::vector<MixedModule> modules, std::vector<MixedImport> imports,
              std::vector<l3::classy::NodePtr> declarations, std::vector<l3::classy::NodePtr> statements,
              l3::classy::NodePtr expression)
      : mods(std::move(modules)),
        specs(std::move(imports)),
        decls(std::move(declarations)),
        stmts(std::move(statements)),
        expr(std::move(expression)) {}

  const std::vector<MixedModule>& modules() const { return mods; }
  const std::vector<MixedImport>& importSpecs() const { return specs; }
  const std::vector<l3::classy::NodePtr>& declarations() const { return decls; }
  const std::vector<l3::classy::NodePtr>& statements() const { return stmts; }
  const l3::classy::NodePtr& expression() const { return expr; }

private:
  std::vector<MixedModule> mods;
  std::vector<MixedImport> specs;
  std::vector<l3::classy::NodePtr> decls;
  std::vector<l3::classy::NodePtr> stmts;
  l3::classy::NodePtr expr;
};

}

#endif
