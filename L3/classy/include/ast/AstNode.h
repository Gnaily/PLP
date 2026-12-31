/**
 * Shared AST base. Holds NodeKind, AstNode and NodePtr.
 * The kind enum lets the machine and checks dispatch without RTTI.
 */
#if !defined(L3_CLASSY_AST_NODE_H)
#define L3_CLASSY_AST_NODE_H

#include <memory>

namespace l3::classy {

enum NodeKind {
  PROGRAM = 1,
  CLASS,
  METHOD,
  DECLARATION,
  ASSIGN,
  IF,
  WHILE,
  FIELD_SET,
  SINGLE_BLOCK,
  BLOCK_SEQ,
  NUM,
  VAR,
  BIN_OP,
  NEW,
  FIELD_GET,
  METHOD_CALL,
  ISA
};

class AstNode {
public:
  virtual NodeKind kind() const = 0;
  virtual ~AstNode() = default;
};

using NodePtr = std::unique_ptr<AstNode>;

}

#endif
