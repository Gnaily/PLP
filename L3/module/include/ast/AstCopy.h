/**
 * copyAst: deep-copies a Classy AST, optionally renaming every ClassName.
 *
 * Needed because Classy's Program owns its class nodes and checkValidity must not
 * consume a module's own AST; the linker reuses the same traversal with a renamer to
 * replace class names with fully qualified names.
 *
 * Purely structural: no validation; throws on unexpected node kinds.
 */
#if !defined(L3_MODULE_AST_COPY_H)
#define L3_MODULE_AST_COPY_H

#include <functional>
#include <string>
#include <vector>

#include "classy/include/ast/Ast.h"

namespace l3::module {

/* ClassName rename function: maps C to M.C during linking, identity otherwise. */
using ClassRenamer = std::function<std::string(const std::string&)>;

/* Deep-copies a node and subtree, applying rename to every ClassName. */
l3::classy::NodePtr copyAst(const l3::classy::AstNode& node, const ClassRenamer& rename);
l3::classy::NodePtr copyAst(const l3::classy::AstNode& node);

std::vector<l3::classy::NodePtr> copyAsts(const std::vector<l3::classy::NodePtr>& nodes,
                                      const ClassRenamer& rename);
std::vector<l3::classy::NodePtr> copyAsts(const std::vector<l3::classy::NodePtr>& nodes);

}

#endif
