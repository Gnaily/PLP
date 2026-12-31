/**
 * Shared AST helpers for CESK machines.
 */
#if !defined(L3_CLASSY_SEMANTICS_INSTRUCTIONS_H)
#define L3_CLASSY_SEMANTICS_INSTRUCTIONS_H

#include <string>
#include <vector>

#include "classy/include/ast/Ast.h"

namespace l3::classy {

/* Validate and cast an AST node in expression position. */
const Expr& asExpression(const AstNode* node, const std::string& place);

/* Flatten a block into instructions in execution order (declarations, then statements). */
std::vector<const AstNode*> blockInstructions(const AstNode& block);

/* Flatten a method body; its tail expression is stored in the frame separately. */
std::vector<const AstNode*> methodInstructions(const Method& method);

}

#endif
