/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Base class for Bare Bones AST nodes.
 *
 * Each production (Program / Statement / Block / Expression) has subclasses,
 * plus Error for input that fails the expected production (Ast+ = Ast + Error).
 */
#if !defined(L1_AST_NODE_H)
#define L1_AST_NODE_H

#include <memory>

namespace ast {

enum NodeKind {
  PROGRAM = 1,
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

// A slot holds either a production node or an Error node.
using NodePtr = std::unique_ptr<AstNode>;

}  // namespace ast

#endif
