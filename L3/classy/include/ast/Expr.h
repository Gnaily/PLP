#if !defined(L3_CLASSY_EXPR_H)
#define L3_CLASSY_EXPR_H

#include "classy/include/ast/AstNode.h"

namespace l3::classy {

class Expr : public AstNode {
public:
  virtual ~Expr() = default;
};

}

#endif
