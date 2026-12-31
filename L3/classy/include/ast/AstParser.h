/**
 * AstParser: S-expression to Classy AST.
 *
 * Checks shape only, not scope or validity: undeclared names, unknown classes and
 * arity mismatches are left to validity checks.
 * - the three receiver positions of object operations must be Variables;
 * - Program and Method end with an Expression, Block does not;
 * - Declarations must precede Statements.
 */
#if !defined(L3_CLASSY_AST_PARSER_H)
#define L3_CLASSY_AST_PARSER_H

#include <memory>
#include <string>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "sexp/include/SimpleSexpr.h"

namespace l3::classy {

class AstParser {
public:
  explicit AstParser(const l3::SimpleSexpr& expr);

  // Whole S-expression must match Program; otherwise throws l3::SyntaxError.
  NodePtr parseProgram();

private:
  NodePtr parseClass(const l3::Seq& item);
  NodePtr parseMethod(const l3::Seq& item);

  // Declaration* Statement* [Expression]
  void parseSequence(const std::vector<std::unique_ptr<l3::SimpleSexpr>>& items, size_t& index,
      std::vector<NodePtr>& declarations, std::vector<NodePtr>& statements,
      NodePtr& expression, bool expectExpression, const std::string& place);

  NodePtr parseDeclaration(const l3::Seq& item);
  NodePtr parseStatement(const l3::Seq& item);
  NodePtr parseBlock(const l3::SimpleSexpr& item);
  NodePtr parseExpression(const l3::SimpleSexpr& item);

  static bool isClassItem(const l3::SimpleSexpr& item);
  static bool isDeclarationForm(const l3::SimpleSexpr& item);
  static bool isStatementForm(const l3::SimpleSexpr& item);

  static const l3::Seq& asSeq(const l3::SimpleSexpr& item, const std::string& place);
  static const std::string& asName(const l3::SimpleSexpr& item, const std::string& place);
  static std::vector<std::string> asNameList(const l3::SimpleSexpr& item, const std::string& place);
  static const std::string& headOf(const l3::Seq& item, const std::string& place);

  const l3::SimpleSexpr& root;
};

}

#endif
