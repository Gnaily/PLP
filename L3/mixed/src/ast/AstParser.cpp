#include "mixed/include/ast/AstParser.h"

#include <string>
#include <utility>

#include "classy/include/ast/AstParser.h"
#include "classy/include/ast/AstParserSupport.h"
#include "mixed/include/ast/MixedImport.h"
#include "sexp/include/Parser.h"
#include "sexp/include/SexprUtil.h"

namespace l3::mixed {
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

MixedSystem AstParser::parseSystem() {
  const Seq& system = asSeq(root, "system");
  const std::vector<std::unique_ptr<SimpleSexpr>>& items = system.items();

  size_t index = 0;
  std::vector<MixedModule> modules;
  while (index < items.size() &&
      (isForm(*items[index], "tmodule") || isForm(*items[index], "module"))) {
    modules.push_back(parseModule(asSeq(*items[index], "module")));
    ++index;
  }

  std::vector<MixedImport> imports;
  while (index < items.size() &&
      (isForm(*items[index], "import") || isForm(*items[index], "timport"))) {
    imports.push_back(parseImport(asSeq(*items[index], "import")));
    ++index;
  }

  if (index < items.size() && (isForm(*items[index], "tmodule") || isForm(*items[index], "module") ||
      isForm(*items[index], "import") || isForm(*items[index], "timport"))) {
    throw SyntaxError("system: module definitions must precede imports, and both must precede the body");
  }

  ProgramBody body = takeBody(parseProgramFromItems(items, index, "system body"));
  if (!body.expression) {
    throw SyntaxError("system body: missing trailing expression");
  }

  return MixedSystem(std::move(modules), std::move(imports), std::move(body.declarations),
      std::move(body.statements), std::move(body.expression));
}

MixedModule AstParser::parseModule(const Seq& item) {
  const bool typed = nameAt(item, 0, "module") == "tmodule";
  const std::string place = typed ? "tmodule" : "module";
  if (item.items().size() < 3) {
    throw SyntaxError(place + ": expected (" + place + " ModuleName import* Class" +
                      (typed ? " Shape)" : ")"));
  }
  const std::string moduleName = nameAt(item, 1, place);

  size_t index = 2;
  std::vector<MixedImport> imports;
  while (index < item.items().size() &&
      (isForm(*item.items()[index], "import") || isForm(*item.items()[index], "timport"))) {
    const Seq& spec = asSeq(*item.items()[index], place + " " + moduleName);
    const bool typeSpec = isForm(spec, "timport");
    if (!typed && typeSpec) {
      throw SyntaxError(place + " " + moduleName + ": untyped module cannot use timport with a Shape");
    }
    imports.push_back(parseImport(spec));
    ++index;
  }

  if (index >= item.items().size()) {
    throw SyntaxError(place + " " + moduleName + ": missing class definition");
  }
  if (!isForm(*item.items()[index], "class")) {
    throw SyntaxError(place + " " + moduleName + ": item " + std::to_string(index + 1) +
                      " must be the single class definition");
  }
  std::unique_ptr<l3::classy::Class> cls =
      l3::classy::parseClass(*item.items()[index], place + " " + moduleName + " class");
  ++index;

  if (!typed) {
    if (index != item.items().size()) {
      throw SyntaxError(place + " " + moduleName + ": untyped module must not have a Shape after the class");
    }
    return MixedModule(moduleName, std::move(imports), std::move(cls));
  }

  if (index >= item.items().size()) {
    throw SyntaxError(place + " " + moduleName + ": missing Shape declaration after class definition");
  }
  std::shared_ptr<const Shape> shape =
      parseShape(*item.items()[index], place + " " + moduleName + " Shape");
  ++index;

  if (index != item.items().size()) {
    throw SyntaxError(place + " " + moduleName + ": extra forms after Shape");
  }

  return MixedModule(moduleName, std::move(imports), std::move(cls), std::move(shape));
}

MixedImport AstParser::parseImport(const Seq& item) {
  const bool typeSpec = isForm(item, "timport");
  const std::string place = typeSpec ? "timport" : "import";
  if (!typeSpec) {
    if (item.items().size() != 2) {
      throw SyntaxError(place + ": expected (import ModuleName)");
    }
    return MixedImport(nameAt(item, 1, place));
  }
  if (item.items().size() != 3) {
    throw SyntaxError(place + ": expected (timport ModuleName Shape)");
  }
  return MixedImport(nameAt(item, 1, place), parseShape(*item.items()[2], place + " Shape"));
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
      throw SyntaxError(place + ": type must be REAL, a Shape, or (U Shape Shape)");
    }
    return Type();
  }

  /* Union (U ...) branches must be Shapes; REAL and nested unions are rejected here so they never enter the AST. */
  if (isForm(item, "U")) {
    const Seq& unionType = asSeq(item, place);
    if (unionType.items().size() != 3) {
      throw SyntaxError(place + ": expected (U Shape Shape) for a union type");
    }
    std::vector<Type> branches;
    for (size_t index = 1; index <= 2; ++index) {
      const SimpleSexpr& branch = *unionType.items()[index];
      if (branch.type() != l3::SEQ || isForm(branch, "U")) {
        throw SyntaxError(place + ": union branches must be Shapes");
      }
      branches.push_back(Type(parseShape(branch, place + " union branch")));
    }
    return Type(branches[0], branches[1]);
  }

  return Type(parseShape(item, place));
}

}
