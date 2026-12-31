#include "classy/include/semantics/Instructions.h"

#include <stdexcept>
#include <string>
#include <vector>

namespace l3::classy {

const Expr& asExpression(const AstNode* node, const std::string& place) {
  if (node == nullptr) {
    throw std::logic_error(place + " is a null slot");
  }
  switch (node->kind()) {
    case NUM:
    case VAR:
    case BIN_OP:
    case NEW:
    case FIELD_GET:
    case METHOD_CALL:
    case ISA:
      return static_cast<const Expr&>(*node);
    default:
      throw std::logic_error(place + " is not an expression");
  }
}

std::vector<const AstNode*> blockInstructions(const AstNode& block) {
  switch (block.kind()) {
    case SINGLE_BLOCK:
      return {static_cast<const SingleBlock&>(block).statement().get()};
    case BLOCK_SEQ: {
      const auto& seq = static_cast<const BlockSeq&>(block);
      std::vector<const AstNode*> instructions;
      instructions.reserve(seq.declarations().size() + seq.statements().size());
      for (const auto& each : seq.declarations()) {
        instructions.push_back(each.get());
      }
      for (const auto& each : seq.statements()) {
        instructions.push_back(each.get());
      }
      return instructions;
    }
    default:
      throw std::logic_error("Block node is not a Block production instance");
  }
}

std::vector<const AstNode*> methodInstructions(const Method& method) {
  std::vector<const AstNode*> instructions;
  instructions.reserve(method.declarations().size() + method.statements().size());
  for (const auto& each : method.declarations()) {
    instructions.push_back(each.get());
  }
  for (const auto& each : method.statements()) {
    instructions.push_back(each.get());
  }
  return instructions;
}

}
