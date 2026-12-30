/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Base AST node for the language.
 *
 * Each production has a matching node type. Error represents source that does not
 * satisfy the expected production.
 *
 * Program     ::= ( Declaration* Statement* Expression )
 * Declaration ::= ( def Variable Expression )
 * Statement   ::= ( Variable = Expression )
 *               | ( if0 Expression Block Block )
 *               | ( while0 Expression Block )
 * Block       ::= Statement
 *               | ( block Declaration* Statement+ )
 * Expression  ::= GoodNumber | Variable
 *               | ( Variable + Variable ) | ( Variable / Variable ) | ( Variable == Variable )
 */
#if !defined(L2_AST_AST_NODE_H)
#define L2_AST_AST_NODE_H

#include <memory>

namespace l2 {

enum NodeKind {
  PROGRAM = 1,
  DECL,
  ASSIGN,
  IF,
  WHILE,
  SINGLE_BLOCK,
  BLOCK_SEQ,
  NUM,
  VAR,
  BIN_OP,
  ERROR
};

class AstNode {
public:
  virtual NodeKind kind() const = 0;
  virtual ~AstNode() = default;
};

// A slot holds either a normal node or an Error.
using NodePtr = std::unique_ptr<AstNode>;

}  // namespace l2

#endif
