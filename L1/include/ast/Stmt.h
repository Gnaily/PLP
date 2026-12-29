/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Statement is one of
 * - (Variable = Expression)
 * - (if0 Expression Block Block)
 * - (while0 Expression Block)
 */
#if !defined(L1_AST_STMT_H)
#define L1_AST_STMT_H

#include <string>

#include "ast/AstNode.h"

namespace ast {

class Stmt : public AstNode {
public:
  virtual ~Stmt() = default;
};

class Assign : public Stmt {
public:
  Assign(std::string name, NodePtr expr) : name(std::move(name)), expr(std::move(expr)) {}
  NodeKind kind() const override { return ASSIGN; }

  const std::string& variable() const { return name; }
  const NodePtr& expression() const { return expr; }

private:
  std::string name;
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

}  // namespace ast

#endif
