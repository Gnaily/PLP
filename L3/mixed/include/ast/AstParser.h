/**
 * AstParser: S-expression to Mixed AST.
 *
 *   MixedSystem  ::= (MixedModule* MixedImport* Declaration* Statement* Expression)
 *   MixedModule  ::= (tmodule ModuleName MixedImport* Class Shape)
 *                  | (module ModuleName Import* Class)
 *   MixedImport  ::= (import ModuleName)
 *                  | (timport ModuleName Shape)
 *   Shape        ::= ((FieldType* ) (MethodType* ))
 *   FieldType    ::= (FieldName Type)
 *   MethodType   ::= (MethodName (Type* ) Type)
 *   Type         ::= REAL | Shape | (U Shape Shape)
 *
 * Reuses l3::classy::AstParser for classes and body. Shape, name and type checks belong
 * to later passes; the only syntax-level semantic restriction is that both branches of
 * (U ...) must be Shapes.
 */
#if !defined(L3_MIXED_AST_PARSER_H)
#define L3_MIXED_AST_PARSER_H

#include <memory>
#include <string>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "mixed/include/ast/MixedSystem.h"
#include "sexp/include/SimpleSexpr.h"

namespace l3::mixed {

/* Precondition: whole S-expression matches MixedSystem; otherwise throws l3::SyntaxError. */
class AstParser {
public:
  explicit AstParser(const l3::SimpleSexpr& expr);

  MixedSystem parseSystem();

private:
  MixedModule parseModule(const l3::Seq& item);
  MixedImport parseImport(const l3::Seq& item);
  std::shared_ptr<const Shape> parseShape(const l3::SimpleSexpr& item,
                                                      const std::string& place);
  Type parseType(const l3::SimpleSexpr& item, const std::string& place);

  const l3::SimpleSexpr& root;
};

}

#endif
