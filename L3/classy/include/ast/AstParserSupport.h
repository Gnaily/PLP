/**
 * Helpers for wrapper parsers that embed Classy AST fragments.
 *
 * Later layers pack parts of their input into a Classy Program shape, parse it with
 * l3::classy::AstParser, and unpack the result.
 */
#if !defined(L3_CLASSY_AST_PARSER_SUPPORT_H)
#define L3_CLASSY_AST_PARSER_SUPPORT_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "classy/include/ast/Program.h"
#include "sexp/include/SimpleSexpr.h"

namespace l3::classy {

/* Program body fields extracted from a Program wrapper. */
struct ProgramBody {
  std::vector<NodePtr> declarations;
  std::vector<NodePtr> statements;
  NodePtr expression;
};

/* Repack items[from..] as a Program for Classy's parser; prefix errors with place. */
std::unique_ptr<Program> parseProgramFromItems(
    const std::vector<std::unique_ptr<SimpleSexpr>>& items, std::size_t from,
    const std::string& place);

/* Move declarations, statements and tail expression out of a freshly built Program. */
ProgramBody takeBody(std::unique_ptr<Program> program);

/* Parse exactly one class definition, discarding the placeholder tail expression. */
std::unique_ptr<Class> parseClass(const SimpleSexpr& item, const std::string& place);

}

#endif
