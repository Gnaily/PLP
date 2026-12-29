/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * AstParser: translate a generic S-expression into a Bare Bones AST.
 *
 * One function per production; input S-expressions are read-only.
 */
#if !defined(L1_AST_PARSER_H)
#define L1_AST_PARSER_H

#include <memory>
#include <string>

#include "ast/AstNode.h"
#include "ast/Program.h"
#include "sexp/SimpleSexpr.h"

namespace ast {

// Bare Bones number literals carry at most one digit after the decimal point.
// The sexp layer accepts a wider lexical form; this predicate runs at the
// AST layer when building a Num.
bool hasAtMostOneDecimalDigit(double value);

class AstParser {
public:
  explicit AstParser(std::unique_ptr<plp::SimpleSexpr> ss);

  // Returns nullptr when the root is not a Program; check ok() for parse success.
  std::unique_ptr<Program> parse();

  bool ok() const { return !failed; }
  const std::string& failure() const { return failureMessage; }

private:
  NodePtr program();
  NodePtr statement(const plp::SimpleSexpr& ss);
  NodePtr assignment(const plp::Seq& seq);
  NodePtr ifStatement(const plp::Seq& seq);
  NodePtr whileStatement(const plp::Seq& seq);
  NodePtr block(const plp::SimpleSexpr& ss);
  NodePtr expression(const plp::SimpleSexpr& ss);
  NodePtr binaryOp(const plp::Seq& seq);

  NodePtr fail(const plp::SimpleSexpr& ss, std::string message);

  std::unique_ptr<plp::SimpleSexpr> ss;
  bool failed = false;
  std::string failureMessage;
};

}  // namespace ast

#endif
