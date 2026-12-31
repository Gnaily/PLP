/* GoodNumber: double in [-1000.0, 1000.0]; literals follow the S-expression number rules. */

#if !defined(L3_CLASSY_NUM_H)
#define L3_CLASSY_NUM_H

#include "classy/include/ast/Expr.h"

namespace l3::classy {

class Num : public Expr {
public:
  explicit Num(double num) : num(num) {}
  NodeKind kind() const override { return NUM; }

  double value() const { return num; }

private:
  double num;
};

}

#endif
