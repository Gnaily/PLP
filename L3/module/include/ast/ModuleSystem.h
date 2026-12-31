/**
 * System ::= (Module* Import* Declaration* Statement* Expression)
 *
 * Modules and imports are two ordered sections, not interleaved. The body fields are
 * flattened and match Classy's Program body shape so linking can collect classes and
 * splice the body directly.
 *
 * Data only: duplicate module names and missing imports belong to validity checks.
 */
#if !defined(L3_MODULE_MODULE_SYSTEM_H)
#define L3_MODULE_MODULE_SYSTEM_H

#include <memory>
#include <utility>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "module/include/ast/Import.h"
#include "module/include/ast/Module.h"

namespace l3::module {

class ModuleSystem {
public:
  ModuleSystem(std::vector<Module> modules, std::vector<Import> imports,
      std::vector<l3::classy::NodePtr> declarations,
      std::vector<l3::classy::NodePtr> statements, l3::classy::NodePtr expression)
      : mods(std::move(modules)),
        specs(std::move(imports)),
        decls(std::move(declarations)),
        stmts(std::move(statements)),
        expr(std::move(expression)) {}

  const std::vector<Module>& modules() const { return mods; }
  const std::vector<Import>& importSpecs() const { return specs; }
  const std::vector<l3::classy::NodePtr>& declarations() const { return decls; }
  const std::vector<l3::classy::NodePtr>& statements() const { return stmts; }
  const l3::classy::NodePtr& expression() const { return expr; }

private:
  std::vector<Module> mods;
  std::vector<Import> specs;
  std::vector<l3::classy::NodePtr> decls;
  std::vector<l3::classy::NodePtr> stmts;
  l3::classy::NodePtr expr;
};

}

#endif
