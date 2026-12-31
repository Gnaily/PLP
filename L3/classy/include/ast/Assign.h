#if !defined(L3_CLASSY_ASSIGN_H)
#define L3_CLASSY_ASSIGN_H

#include <memory>
#include <string>
#include <utility>

#include "classy/include/ast/Stmt.h"

namespace l3::classy {

class Assign : public Stmt {
public:
  Assign(std::string name, NodePtr expr) : name(std::move(name)), expr(std::move(expr)) {}
  NodeKind kind() const override { return ASSIGN; }

  const std::string& variable() const { return name; }
  const NodePtr& expression() const { return expr; }

private:
  std::string name;
  NodePtr expr;
};

}

#endif
