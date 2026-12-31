#if !defined(L3_CLASSY_BLOCK_H)
#define L3_CLASSY_BLOCK_H

#include "classy/include/ast/AstNode.h"

namespace l3::classy {

class Block : public AstNode {
public:
  virtual ~Block() = default;
};

}

#endif
