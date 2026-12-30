/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Expression is one of
 * - GoodNumber
 * - Variable
 * - ( Variable + Variable )
 * - ( Variable / Variable )
 * - ( Variable == Variable )
 *
 * GoodNumber is a double in [-1000.0, +1000.0]. Range is checked by AstParser.
 *
 * Binary operands are Variables in valid programs, but slots accept Error nodes so
 * parse/validation failures can be attached to a specific position.
 */
#if !defined(L2_AST_EXPR_H)
#define L2_AST_EXPR_H

#include <string>

#include "ast/AstNode.h"

namespace l2 {

class Expr : public AstNode {
public:
  virtual ~Expr() = default;
};

class Num : public Expr {
public:
  explicit Num(double num) : num(num) {}
  NodeKind kind() const override { return NUM; }

  double value() const { return num; }

private:
  double num;
};

class Var : public Expr {
public:
  explicit Var(std::string name) : name(std::move(name)) {}
  NodeKind kind() const override { return VAR; }

  const std::string& value() const { return name; }

private:
  std::string name;
};

enum class BinOpKind { ADD, DIV, EQ };

class BinOp : public Expr {
public:
  BinOp(BinOpKind op, NodePtr left, NodePtr right)
      : op(op), left(std::move(left)), right(std::move(right)) {}
  NodeKind kind() const override { return BIN_OP; }

  BinOpKind operation() const { return op; }

  /* Slot holds a Var or an Error. */
  const NodePtr& leftOperand() const { return left; }
  const NodePtr& rightOperand() const { return right; }

private:
  BinOpKind op;
  NodePtr left;
  NodePtr right;
};

}  // namespace l2

#endif
