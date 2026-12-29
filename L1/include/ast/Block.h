/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Block is one of
 * - Statement
 * - (block Statement+)
 */
#if !defined(L1_AST_BLOCK_H)
#define L1_AST_BLOCK_H

#include <vector>

#include "ast/AstNode.h"

namespace ast {

class Block : public AstNode {
public:
  virtual ~Block() = default;
};

class SingleBlock : public Block {
public:
  explicit SingleBlock(NodePtr stmt) : stmt(std::move(stmt)) {}
  NodeKind kind() const override { return SINGLE_BLOCK; }

  const NodePtr& statement() const { return stmt; }

private:
  NodePtr stmt;
};

class BlockSeq : public Block {
public:
  explicit BlockSeq(std::vector<NodePtr> stmts) : stmts(std::move(stmts)) {}
  NodeKind kind() const override { return BLOCK_SEQ; }

  const std::vector<NodePtr>& statements() const { return stmts; }

private:
  std::vector<NodePtr> stmts;
};

}  // namespace ast

#endif
