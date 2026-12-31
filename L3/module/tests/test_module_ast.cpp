/* Unit tests for Module AST shape: parses source via l3::Parser -> l3::module::AstParser and checks fields. Syntax errors are covered by fixtures. */
#include <iostream>
#include <stdexcept>
#include <string>

#include "classy/include/ast/Ast.h"
#include "classy/include/ast/AstParser.h"
#include "module/include/ast/AstParser.h"
#include "sexp/include/Parser.h"

namespace {

void expect(bool condition, const std::string& what) {
  if (!condition) {
    throw std::runtime_error("failed: " + what);
  }
}

l3::module::ModuleSystem parse(const std::string& source) {
  l3::Parser sparser(source);
  const std::unique_ptr<l3::SimpleSexpr> sexp = sparser.parse();
  l3::module::AstParser parser(*sexp);
  return parser.parseSystem();
}

/* (module M (class C ())) (import M) (def x 1.0) (x = 2.0) (new C ()) */
void testFullSystem() {
  const l3::module::ModuleSystem system = parse(
      "((module M (class C ())) (import M) (def x 1.0) (x = 2.0) (new C ()))");

  expect(system.modules().size() == 1, "module count");
  expect(system.modules()[0].moduleName() == "M", "module name M");
  expect(system.modules()[0].importSpecs().empty(), "module M has no imports");
  expect(system.modules()[0].classDefinition().className() == "C", "class name C in module M");

  expect(system.importSpecs().size() == 1, "system body import count");
  expect(system.importSpecs()[0].moduleName() == "M", "body imports module M");

  expect(system.declarations().size() == 1, "body declaration count");
  expect(system.declarations()[0]->kind() == l3::classy::DECLARATION, "first declaration is def");
  expect(static_cast<const l3::classy::Declaration&>(*system.declarations()[0]).variable() == "x",
      "declares x");

  expect(system.statements().size() == 1, "body statement count");
  expect(system.statements()[0]->kind() == l3::classy::ASSIGN, "single statement is assignment");
  expect(static_cast<const l3::classy::Assign&>(*system.statements()[0]).variable() == "x",
      "assigns to x");

  expect(system.expression() != nullptr, "body has tail expression");
  expect(system.expression()->kind() == l3::classy::NEW, "tail expression is new");
  expect(static_cast<const l3::classy::New&>(*system.expression()).classOf() == "C",
      "new creates class C");
}

/* Empty module/import lists; body only needs the tail expression. */
void testBareBody() {
  const l3::module::ModuleSystem system = parse("(1.0)");
  expect(system.modules().empty(), "no modules");
  expect(system.importSpecs().empty(), "no imports");
  expect(system.declarations().empty(), "no declarations");
  expect(system.statements().empty(), "no statements");
  expect(system.expression()->kind() == l3::classy::NUM, "tail expression is a number");
  expect(static_cast<const l3::classy::Num&>(*system.expression()).value() == 1.0, "numeric value 1.0");
}

/* Module-local import and class definition reusing Classy syntax (fields + methods). */
void testModuleWithImportsAndMethods() {
  const l3::module::ModuleSystem system = parse(
      "((module M (class C ()))"
      " (module K (import M) (class D (f g) (method m (y) (def z 1.0) (z = y) z)))"
      " (import K)"
      " (new D ()))");

  expect(system.modules().size() == 2, "module count");
  const l3::module::Module& k = system.modules()[1];
  expect(k.moduleName() == "K", "second module name K");
  expect(k.importSpecs().size() == 1, "K has one import");
  expect(k.importSpecs()[0].moduleName() == "M", "K imports M");
  expect(k.classDefinition().className() == "D", "class name D in K");
  expect(k.classDefinition().fieldNames().size() == 2, "class D has two fields");
  expect(k.classDefinition().methodDefinitions().size() == 1, "class D has one method");
  expect(k.classDefinition().methodDefinitions()[0]->kind() == l3::classy::METHOD, "node is a method");
  const l3::classy::Method& method =
      static_cast<const l3::classy::Method&>(*k.classDefinition().methodDefinitions()[0]);
  expect(method.methodName() == "m", "method name m");
  expect(method.parameters().size() == 1, "method m has one parameter");
  expect(method.declarations().size() == 1, "method body has one declaration");
  expect(method.statements().size() == 1, "method body has one statement");
}

}

int main() {
  try {
    testFullSystem();
    testBareBody();
    testModuleWithImportsAndMethods();
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 1;
  }
  std::cout << "passed 3 groups, failed 0\n";
  return 0;
}
