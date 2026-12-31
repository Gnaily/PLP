#include "module/include/ast/AstParser.h"

#include <string>
#include <utility>

#include "classy/include/ast/AstParser.h"
#include "classy/include/ast/AstParserSupport.h"
#include "sexp/include/Parser.h"
#include "sexp/include/SexprUtil.h"

namespace l3::module {
namespace {

using l3::Seq;
using l3::SimpleSexpr;
using l3::SyntaxError;
using l3::asSeq;
using l3::classy::ProgramBody;
using l3::classy::parseProgramFromItems;
using l3::classy::takeBody;
using l3::isForm;
using l3::nameAt;

}

AstParser::AstParser(const SimpleSexpr& expr) : root(expr) {}

ModuleSystem AstParser::parseSystem() {
  const Seq& system = asSeq(root, "system");
  const std::vector<std::unique_ptr<SimpleSexpr>>& items = system.items();

  size_t index = 0;
  std::vector<Module> modules;
  while (index < items.size() && isForm(*items[index], "module")) {
    modules.push_back(parseModule(asSeq(*items[index], "module")));
    ++index;
  }

  std::vector<Import> imports;
  while (index < items.size() && isForm(*items[index], "import")) {
    imports.push_back(parseImport(asSeq(*items[index], "import")));
    ++index;
  }

  if (index < items.size() && (isForm(*items[index], "module") || isForm(*items[index], "import"))) {
    throw SyntaxError("system: module definitions must precede imports, and both must precede the body");
  }

  ProgramBody body = takeBody(parseProgramFromItems(items, index, "system body"));
  if (!body.expression) {
    throw SyntaxError("system body: missing trailing expression");
  }

  return ModuleSystem(std::move(modules), std::move(imports), std::move(body.declarations),
                      std::move(body.statements), std::move(body.expression));
}

Module AstParser::parseModule(const Seq& item) {
  const std::string place = "module";
  if (item.items().size() < 3) {
    throw SyntaxError(place + ": expected (module ModuleName Import* Class)");
  }
  const std::string moduleName = nameAt(item, 1, place);

  size_t index = 2;
  std::vector<Import> imports;
  while (index < item.items().size() && isForm(*item.items()[index], "import")) {
    imports.push_back(parseImport(asSeq(*item.items()[index], "module " + moduleName)));
    ++index;
  }

  if (index >= item.items().size()) {
    throw SyntaxError("module " + moduleName + ": missing class definition");
  }
  if (!isForm(*item.items()[index], "class")) {
    throw SyntaxError("module " + moduleName + ": item " + std::to_string(index + 1) +
                      " must be the single class definition");
  }
  std::unique_ptr<l3::classy::Class> cls =
      l3::classy::parseClass(*item.items()[index], "module " + moduleName + " class");
  if (index + 1 != item.items().size()) {
    throw SyntaxError("module " + moduleName + ": extra forms after class definition");
  }

  return Module(moduleName, std::move(imports), std::move(cls));
}

Import AstParser::parseImport(const Seq& item) {
  const std::string place = "import";
  if (item.items().size() != 2) {
    throw SyntaxError(place + ": expected (import ModuleName)");
  }
  return Import(nameAt(item, 1, place));
}

}
