#if !defined(L3_CLASSY_METHOD_H)
#define L3_CLASSY_METHOD_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/AstNode.h"

namespace l3::classy {

class Method : public AstNode {
public:
  Method(std::string name, std::vector<std::string> parameters, std::vector<NodePtr> declarations,
      std::vector<NodePtr> statements, NodePtr expr)
      : name(std::move(name)),
        params(std::move(parameters)),
        decls(std::move(declarations)),
        stmts(std::move(statements)),
        expr(std::move(expr)) {}
  NodeKind kind() const override { return METHOD; }

  const std::string& methodName() const { return name; }
  const std::vector<std::string>& parameters() const { return params; }
  const std::vector<NodePtr>& declarations() const { return decls; }
  const std::vector<NodePtr>& statements() const { return stmts; }
  const NodePtr& expression() const { return expr; }

private:
  std::string name;
  std::vector<std::string> params;
  std::vector<NodePtr> decls;
  std::vector<NodePtr> stmts;
  NodePtr expr;
};

}

#endif
