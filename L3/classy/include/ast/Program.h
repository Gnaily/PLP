#if !defined(L3_CLASSY_PROGRAM_H)
#define L3_CLASSY_PROGRAM_H

#include <memory>
#include <utility>
#include <vector>

#include "classy/include/ast/AstNode.h"

namespace l3::classy {

class Program : public AstNode {
public:
  Program(std::vector<NodePtr> classes, std::vector<NodePtr> declarations,
          std::vector<NodePtr> statements, NodePtr expr)
      : classes(std::move(classes)),
        decls(std::move(declarations)),
        stmts(std::move(statements)),
        expr(std::move(expr)) {}
  NodeKind kind() const override { return PROGRAM; }

  const std::vector<NodePtr>& classDefinitions() const { return classes; }
  const std::vector<NodePtr>& declarations() const { return decls; }
  const std::vector<NodePtr>& statements() const { return stmts; }
  const NodePtr& expression() const { return expr; }

  /* Move out fields for callers that unwrap a Program wrapper. */
  std::vector<NodePtr> takeClassDefinitions() { return std::move(classes); }
  std::vector<NodePtr> takeDeclarations() { return std::move(decls); }
  std::vector<NodePtr> takeStatements() { return std::move(stmts); }
  NodePtr takeExpression() { return std::move(expr); }

private:
  std::vector<NodePtr> classes;
  std::vector<NodePtr> decls;
  std::vector<NodePtr> stmts;
  NodePtr expr;
};

}

#endif
