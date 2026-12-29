/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Expression is one of
 * - Number
 * - Variable
 * - (Variable + Variable)
 * - (Variable / Variable)
 * - (Variable == Variable)
 */
#if !defined(L1_AST_EXPR_H)
#define L1_AST_EXPR_H

#include <string>

#include "ast/AstNode.h"

namespace ast {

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

/* Both operands of the binary operators are Variables, so operand names are stored. */
class BinOp : public Expr {
public:
  BinOp(BinOpKind op, std::string left, std::string right)
      : op(op), left(std::move(left)), right(std::move(right)) {}
  NodeKind kind() const override { return BIN_OP; }

  BinOpKind operation() const { return op; }
  const std::string& leftOperand() const { return left; }
  const std::string& rightOperand() const { return right; }

private:
  BinOpKind op;
  std::string left;
  std::string right;
};

}  // namespace ast

#endif
