/* Block ::= (block Declaration* Statement+); introduces a scope (see Validity). */

#if !defined(L3_CLASSY_BLOCK_SEQ_H)
#define L3_CLASSY_BLOCK_SEQ_H

#include <memory>
#include <utility>
#include <vector>

#include "classy/include/ast/Block.h"

namespace l3::classy {

class BlockSeq : public Block {
public:
  BlockSeq(std::vector<NodePtr> declarations, std::vector<NodePtr> statements)
      : decls(std::move(declarations)), stmts(std::move(statements)) {}
  NodeKind kind() const override { return BLOCK_SEQ; }

  const std::vector<NodePtr>& declarations() const { return decls; }
  const std::vector<NodePtr>& statements() const { return stmts; }

private:
  std::vector<NodePtr> decls;
  std::vector<NodePtr> stmts;
};

}

#endif
