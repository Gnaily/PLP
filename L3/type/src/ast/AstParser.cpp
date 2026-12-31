#include "type/include/ast/AstParser.h"

#include <string>
#include <utility>

#include "classy/include/ast/AstParser.h"
#include "classy/include/ast/AstParserSupport.h"
#include "sexp/include/Parser.h"
#include "sexp/include/SexprUtil.h"
#include "type/include/ast/Type.h"

namespace l3::type {
namespace {

using l3::Name;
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

TypedSystem AstParser::parseSystem() {
  const Seq& system = asSeq(root, "system");
  const std::vector<std::unique_ptr<SimpleSexpr>>& items = system.items();

  size_t index = 0;
  std::vector<TypedModule> modules;
  while (index < items.size() && isForm(*items[index], "tmodule")) {
    modules.push_back(parseModule(asSeq(*items[index], "tmodule")));
    ++index;
  }

  std::vector<l3::module::Import> imports;
  while (index < items.size() && isForm(*items[index], "import")) {
    imports.push_back(parseImport(asSeq(*items[index], "import")));
    ++index;
  }

  if (index < items.size() &&
      (isForm(*items[index], "tmodule") || isForm(*items[index], "import"))) {
    throw SyntaxError("system: module definitions must precede imports, and both must precede the body");
  }

  ProgramBody body = takeBody(parseProgramFromItems(items, index, "system body"));
  if (!body.expression) {
    throw SyntaxError("system body: missing trailing expression");
  }

  return TypedSystem(std::move(modules), std::move(imports), std::move(body.declarations),
      std::move(body.statements), std::move(body.expression));
}

TypedModule AstParser::parseModule(const Seq& item) {
  const std::string place = "tmodule";
  if (item.items().size() < 4) {
    throw SyntaxError(place + ": expected (tmodule ModuleName Import* Class Shape)");
  }
  const std::string moduleName = nameAt(item, 1, place);

  size_t index = 2;
  std::vector<l3::module::Import> imports;
  while (index < item.items().size() && isForm(*item.items()[index], "import")) {
    imports.push_back(parseImport(asSeq(*item.items()[index], "tmodule " + moduleName)));
    ++index;
  }

  if (index >= item.items().size()) {
    throw SyntaxError("tmodule " + moduleName + ": missing class definition");
  }
  if (!isForm(*item.items()[index], "class")) {
    throw SyntaxError("tmodule " + moduleName + ": item " + std::to_string(index + 1) +
                      " must be the single class definition");
  }
  std::unique_ptr<l3::classy::Class> cls =
      l3::classy::parseClass(*item.items()[index], "tmodule " + moduleName + " class");
  ++index;

  if (index >= item.items().size()) {
    throw SyntaxError("tmodule " + moduleName + ": missing Shape declaration after class definition");
  }
  std::shared_ptr<const Shape> shape =
      parseShape(*item.items()[index], "tmodule " + moduleName + " Shape");
  ++index;

  if (index != item.items().size()) {
    throw SyntaxError("tmodule " + moduleName + ": extra forms after Shape");
  }

  return TypedModule(moduleName, std::move(imports), std::move(cls), std::move(shape));
}

l3::module::Import AstParser::parseImport(const Seq& item) {
  const std::string place = "import";
  if (item.items().size() != 2) {
    throw SyntaxError(place + ": expected (import ModuleName)");
  }
  return l3::module::Import(nameAt(item, 1, place));
}

std::shared_ptr<const Shape> AstParser::parseShape(const SimpleSexpr& item,
    const std::string& place) {
  const Seq& shape = asSeq(item, place);
  if (shape.items().size() != 2) {
    throw SyntaxError(place + ": expected ((FieldType*) (MethodType*))");
  }

  const Seq& fieldItems = asSeq(*shape.items()[0], place + " fields section");
  std::vector<FieldType> fields;
  fields.reserve(fieldItems.items().size());
  for (const auto& each : fieldItems.items()) {
    const Seq& entry = asSeq(*each, place + " field");
    if (entry.items().size() != 2) {
      throw SyntaxError(place + ": expected (FieldName Type)");
    }
    fields.push_back(FieldType{nameAt(entry, 0, place), parseType(*entry.items()[1], place)});
  }

  const Seq& methodItems = asSeq(*shape.items()[1], place + " methods section");
  std::vector<MethodType> methods;
  methods.reserve(methodItems.items().size());
  for (const auto& each : methodItems.items()) {
    const Seq& entry = asSeq(*each, place + " method");
    if (entry.items().size() < 2) {
      throw SyntaxError(place + ": expected (MethodName (Type*) Type)");
    }
    MethodType signature;
    signature.name = nameAt(entry, 0, place);
    const Seq& params = asSeq(*entry.items()[1], place + " method parameter types");
    for (const auto& param : params.items()) {
      signature.params.push_back(parseType(*param, place));
    }
    if (entry.items().size() != 3) {
      throw SyntaxError(place + ": expected (MethodName (Type*) Type)");
    }
    signature.ret = parseType(*entry.items()[2], place);
    methods.push_back(std::move(signature));
  }

  return std::make_shared<const Shape>(std::move(fields), std::move(methods));
}

Type AstParser::parseType(const SimpleSexpr& item, const std::string& place) {
  if (item.type() == l3::NAME) {
    if (static_cast<const Name&>(item).value() != "REAL") {
      throw SyntaxError(place + ": type must be REAL or a Shape");
    }
    return Type();
  }
  return Type(parseShape(item, place));
}

}
