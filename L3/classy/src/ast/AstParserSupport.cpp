#include "classy/include/ast/AstParserSupport.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/AstParser.h"
#include "sexp/include/Parser.h"
#include "sexp/include/SexprUtil.h"

namespace l3::classy {

using l3::Number;
using l3::Seq;
using l3::SimpleSexpr;
using l3::SyntaxError;
using l3::cloneSexpr;

std::unique_ptr<Program> parseProgramFromItems(
    const std::vector<std::unique_ptr<SimpleSexpr>>& items, std::size_t from,
    const std::string& place) {
  auto wrapped = std::make_unique<Seq>();
  for (std::size_t index = from; index < items.size(); ++index) {
    wrapped->add(cloneSexpr(*items[index]));
  }
  AstParser parser(*wrapped);
  try {
    std::unique_ptr<AstNode> parsed = parser.parseProgram();
    return std::unique_ptr<Program>(static_cast<Program*>(parsed.release()));
  } catch (const SyntaxError& e) {
    throw SyntaxError(place + ": " + e.what());
  }
}

ProgramBody takeBody(std::unique_ptr<Program> program) {
  ProgramBody body;
  body.declarations = program->takeDeclarations();
  body.statements = program->takeStatements();
  body.expression = program->takeExpression();
  return body;
}

std::unique_ptr<Class> parseClass(const SimpleSexpr& item, const std::string& place) {
  std::vector<std::unique_ptr<SimpleSexpr>> wrapped;
  wrapped.push_back(cloneSexpr(item));
  wrapped.push_back(std::make_unique<Number>(1.0));  // placeholder tail expression

  std::unique_ptr<Program> program = parseProgramFromItems(wrapped, 0, place);
  std::vector<NodePtr> classes = program->takeClassDefinitions();
  if (classes.size() != 1) {
    throw SyntaxError(place + ": expected exactly one class definition");
  }
  return std::unique_ptr<Class>(static_cast<Class*>(classes.front().release()));
}

}
