/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Parses a generic S-expression (sexp::SimpleSexpr) into a Core AST.
 *
 * One function per production. Each function uses one conditional with one branch
 * per alternative plus a final Error branch. The input is read-only.
 */
#if !defined(L2_AST_AST_PARSER_H)
#define L2_AST_AST_PARSER_H

#include <memory>
#include <string>

#include "ast/AstNode.h"
#include "ast/Program.h"
#include "sexpr/SimpleSexpr.h"

namespace l2 {

class AstParser {
public:
  explicit AstParser(std::unique_ptr<plp::SimpleSexpr> ss);

  // The whole input must be one Program. Returns nullptr when the top-level shape is invalid.
  std::unique_ptr<Program> parse();

  bool ok() const { return !failed; }
  const std::string& failure() const { return failureMessage; }

private:
  NodePtr program();
  NodePtr declaration(const plp::Seq& seq);
  NodePtr statement(const plp::SimpleSexpr& ss);
  NodePtr assignment(const plp::Seq& seq);
  NodePtr ifStatement(const plp::Seq& seq);
  NodePtr whileStatement(const plp::Seq& seq);
  NodePtr block(const plp::SimpleSexpr& ss);
  NodePtr expression(const plp::SimpleSexpr& ss);
  NodePtr binaryOp(const plp::Seq& seq);

  // Slot that requires a Variable: produces Var on success, or Error in place on failure.
  NodePtr variableSlot(const plp::SimpleSexpr& ss, std::string message);

  NodePtr fail(const plp::SimpleSexpr& ss, std::string message);

  std::unique_ptr<plp::SimpleSexpr> ss;
  bool failed = false;
  std::string failureMessage;
};

}  // namespace l2

#endif
