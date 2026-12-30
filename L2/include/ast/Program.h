/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Program is one of
 * - ( Declaration* Statement* Expression )
 *
 * Declarations, statements, and the final expression are stored separately.
 * Each slot holds either the expected node kind or an Error.
 */
#if !defined(L2_AST_PROGRAM_H)
#define L2_AST_PROGRAM_H

#include <vector>

#include "ast/AstNode.h"

namespace l2 {

class Program : public AstNode {
public:
  Program(std::vector<NodePtr> decls, std::vector<NodePtr> stmts, NodePtr expr)
      : decls(std::move(decls)), stmts(std::move(stmts)), expr(std::move(expr)) {}
  NodeKind kind() const override { return PROGRAM; }

  const std::vector<NodePtr>& declarations() const { return decls; }
  const std::vector<NodePtr>& statements() const { return stmts; }
  const NodePtr& expression() const { return expr; }

private:
  std::vector<NodePtr> decls;
  std::vector<NodePtr> stmts;
  NodePtr expr;
};

}  // namespace l2

#endif
