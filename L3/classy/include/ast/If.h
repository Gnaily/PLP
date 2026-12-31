#if !defined(L3_CLASSY_IF_H)
#define L3_CLASSY_IF_H

#include <memory>
#include <utility>

#include "classy/include/ast/Stmt.h"

namespace l3::classy {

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

}

#endif
