#if !defined(L3_CLASSY_STMT_H)
#define L3_CLASSY_STMT_H

#include "classy/include/ast/AstNode.h"

namespace l3::classy {

class Stmt : public AstNode {
public:
  virtual ~Stmt() = default;
};

}

#endif
