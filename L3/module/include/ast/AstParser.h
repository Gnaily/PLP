/**
 * AstParser: S-expression to Module AST.
 *
 * Shape only; duplicate module names, missing imports and undeclared body names are
 * left to validity checks.
 *
 * Reuses l3::classy::AstParser via its Program shape (Class* Declaration* Statement*
 * Expression): a system body is packed as a zero-class Program, and a module's class
 * is wrapped as (class ... 1.0) to satisfy the trailing expression requirement.
 * Classy syntax rules therefore have a single implementation.
 */
#if !defined(L3_MODULE_AST_PARSER_H)
#define L3_MODULE_AST_PARSER_H

#include <memory>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "module/include/ast/ModuleSystem.h"
#include "sexp/include/SimpleSexpr.h"

namespace l3::module {

/* Uses l3::SyntaxError: the CLI reports "syntax error" by exception type; details are in what(). */
class AstParser {
public:
  explicit AstParser(const l3::SimpleSexpr& expr);

  /* Precondition: whole S-expression matches System; otherwise throws l3::SyntaxError. */
  ModuleSystem parseSystem();

private:
  Module parseModule(const l3::Seq& item);
  Import parseImport(const l3::Seq& item);

  const l3::SimpleSexpr& root;
};

}

#endif
