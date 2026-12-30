/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Statement is one of
 * - ( Variable = Expression )
 * - ( if0 Expression Block Block )
 * - ( while0 Expression Block )
 *
 * The assignment left-hand side is a slot. It must be a Variable in valid programs,
 * and the validity checker may replace it with an Error.
 */
#if !defined(L2_AST_STMT_H)
#define L2_AST_STMT_H

#include <string>

#include "ast/AstNode.h"

namespace l2 {

class Stmt : public AstNode {
public:
  virtual ~Stmt() = default;
};

class Assign : public Stmt {
public:
  Assign(NodePtr target, NodePtr expr) : lhs(std::move(target)), expr(std::move(expr)) {}
  NodeKind kind() const override { return ASSIGN; }

  /* Slot holds a Var or an Error. */
  const NodePtr& target() const { return lhs; }
  const NodePtr& expression() const { return expr; }

private:
  NodePtr lhs;
  NodePtr expr;
};

class If : public Stmt {
public:
  If(NodePtr test, NodePtr thenBlock, NodePtr elseBlock)
      : test(std::move(test)), thenBlock(std::move(thenBlock)), elseBlock(std::move(elseBlock)) {}
  NodeKind kind() const override { return IF; }

  const NodePtr& condition() const { return test; }
  const NodePtr& consequent() const { return thenBlock; }
  const NodePtr& alternative() const { return elseBlock; }

private:
  NodePtr test;
  NodePtr thenBlock;
  NodePtr elseBlock;
};

class While : public Stmt {
public:
  While(NodePtr test, NodePtr body) : test(std::move(test)), body(std::move(body)) {}
  NodeKind kind() const override { return WHILE; }

  const NodePtr& condition() const { return test; }
  const NodePtr& loopBody() const { return body; }

private:
  NodePtr test;
  NodePtr body;
};

}  // namespace l2

#endif
