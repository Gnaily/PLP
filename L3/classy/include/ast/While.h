#if !defined(L3_CLASSY_WHILE_H)
#define L3_CLASSY_WHILE_H

#include <memory>
#include <utility>

#include "classy/include/ast/Stmt.h"

namespace l3::classy {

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

}

#endif
