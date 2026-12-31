/* (def Variable Expression) */

#if !defined(L3_CLASSY_DECLARATION_H)
#define L3_CLASSY_DECLARATION_H

#include <memory>
#include <string>
#include <utility>

#include "classy/include/ast/AstNode.h"

namespace l3::classy {

class Declaration : public AstNode {
public:
  Declaration(std::string name, NodePtr expr) : name(std::move(name)), expr(std::move(expr)) {}
  NodeKind kind() const override { return DECLARATION; }

  const std::string& variable() const { return name; }
  const NodePtr& expression() const { return expr; }

private:
  std::string name;
  NodePtr expr;
};

}

#endif
