/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Block is one of
 * - Statement
 * - ( block Declaration* Statement+ )
 *
 * BlockSeq stores declarations followed by one or more statements.
 */
#if !defined(L2_AST_BLOCK_H)
#define L2_AST_BLOCK_H

#include <vector>

#include "ast/AstNode.h"

namespace l2 {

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
  BlockSeq(std::vector<NodePtr> decls, std::vector<NodePtr> stmts)
      : decls(std::move(decls)), stmts(std::move(stmts)) {}
  NodeKind kind() const override { return BLOCK_SEQ; }

  const std::vector<NodePtr>& declarations() const { return decls; }
  const std::vector<NodePtr>& statements() const { return stmts; }

private:
  std::vector<NodePtr> decls;
  std::vector<NodePtr> stmts;
};

}  // namespace l2

#endif
