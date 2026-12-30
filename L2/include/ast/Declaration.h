/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Declaration is one of
 * - ( def Variable Expression )
 *
 * "def" is a keyword. Declarations appear at top level and inside blocks.
 */
#if !defined(L2_AST_DECLARATION_H)
#define L2_AST_DECLARATION_H

#include <string>

#include "ast/AstNode.h"

namespace l2 {

class Declaration : public AstNode {
public:
  Declaration(std::string name, NodePtr expr)
      : name(std::move(name)), expr(std::move(expr)) {}
  NodeKind kind() const override { return DECL; }

  const std::string& variable() const { return name; }
  const NodePtr& expression() const { return expr; }

private:
  std::string name;
  NodePtr expr;
};

}  // namespace l2

#endif
