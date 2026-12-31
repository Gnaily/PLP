/* Block ::= Statement */

#if !defined(L3_CLASSY_SINGLE_BLOCK_H)
#define L3_CLASSY_SINGLE_BLOCK_H

#include <memory>
#include <utility>

#include "classy/include/ast/Block.h"

namespace l3::classy {

class SingleBlock : public Block {
public:
  explicit SingleBlock(NodePtr stmt) : stmt(std::move(stmt)) {}
  NodeKind kind() const override { return SINGLE_BLOCK; }

  const NodePtr& statement() const { return stmt; }

private:
  NodePtr stmt;
};

}

#endif
