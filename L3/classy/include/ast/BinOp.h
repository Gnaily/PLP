/* Binary operators take Variable operands only. */

#if !defined(L3_CLASSY_BIN_OP_H)
#define L3_CLASSY_BIN_OP_H

#include <string>
#include <utility>

#include "classy/include/ast/Expr.h"

namespace l3::classy {

/* Binary operator kinds; operands are Variable names, not expressions. */
enum class BinOpKind { ADD, DIV, EQ };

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

}

#endif
