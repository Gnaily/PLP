/**
 * AstParser: S-expression to Types AST.
 *
 *   TypedSystem ::= (TypedModule* Import* Declaration* Statement* Expression)
 *   TypedModule ::= (tmodule ModuleName Import* Class Shape)
 *   Import      ::= (import ModuleName)
 *   Shape       ::= ((FieldType* ) (MethodType* ))
 *   FieldType   ::= (FieldName Type)
 *   MethodType  ::= (MethodName (Type* ) Type)
 *   Type        ::= REAL | Shape
 *
 * Reuses l3::classy::AstParser: the class is wrapped as (class ... 1.0) and the body is
 * packed as a Classy Program, so Classy syntax has a single implementation.
 * Shape validation, name checks and type checking belong to later passes; variable
 * declarations are untyped and inferred by the type checker.
 */
#if !defined(L3_TYPE_AST_PARSER_H)
#define L3_TYPE_AST_PARSER_H

#include <memory>
#include <string>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "sexp/include/SimpleSexpr.h"
#include "type/include/ast/TypedSystem.h"

namespace l3::type {

/* Precondition: whole S-expression matches TypedSystem; otherwise throws l3::SyntaxError. */
class AstParser {
public:
  explicit AstParser(const l3::SimpleSexpr& expr);

  TypedSystem parseSystem();

private:
  TypedModule parseModule(const l3::Seq& item);
  l3::module::Import parseImport(const l3::Seq& item);
  std::shared_ptr<const Shape> parseShape(const l3::SimpleSexpr& item,
                                          const std::string& place);
  Type parseType(const l3::SimpleSexpr& item, const std::string& place);

  const l3::SimpleSexpr& root;
};

}

#endif
