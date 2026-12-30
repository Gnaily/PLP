/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Scope/validity check: determines whether every variable reference is bound by a declaration.
 *
 * The entry point is closedProgram. It returns a new tree where each undeclared
 * variable reference is replaced by an Error node carrying that name.
 *
 * Scope rules:
 * - Top-level declarations are processed in order: a declaration initializer sees only
 *   earlier declarations; statements and the final expression see all declarations.
 * - Declarations inside a block are local to that block (checked against a copied environment).
 * - A single-statement block has no local declarations and is checked in the current environment.
 *
 * Checked variable slots: expression variables, binary operands, and assignment left-hand sides.
 */
#if !defined(L2_VALIDITY_VALIDITY_H)
#define L2_VALIDITY_VALIDITY_H

#include <string>
#include <vector>

#include "ast/Program.h"

namespace l2 {

/* Precondition: program contains no Error nodes (parsing already succeeded).
 * The input is not modified; a new tree is returned. */
Program closedProgram(const Program& program);

/* Collect undeclared variable names in order of appearance, without duplicates.
 * Errors produced by this checker store the variable name in text(). */
std::vector<std::string> undeclaredNames(const Program& program);

}  // namespace l2

#endif
