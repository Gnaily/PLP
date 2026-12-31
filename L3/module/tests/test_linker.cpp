/* Unit tests for the linker: checks the produced Classy program (not execution) and that it passes Classy validity. */
#include <iostream>
#include <stdexcept>
#include <string>

#include "classy/include/ast/Ast.h"
#include "classy/include/ast/AstParser.h"
#include "classy/include/validity/Validity.h"
#include "module/include/ast/AstParser.h"
#include "module/include/semantics/Linker.h"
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

l3::classy::Program linkOf(const std::string& source) { return l3::module::link(parse(source)); }

void expectValid(const l3::classy::Program& program) {
  l3::classy::checkValidity(program);  // Throws on Classy validity violations.
}

void testQualifiedNames() {
  /* K's class D creates imported M.C in a method; the body creates K.D. */
  const l3::classy::Program program = linkOf(
      "((module M (class C (f) (method get () (this --> f))))"
      " (module K (import M) (class D () (method make (x) (new C (x)))))"
      " (import K)"
      " (def d (new D ()))"
      " (def one 1.0)"
      " (def ignored (d --> make (one)))"
      " (d --> get ()))");

  expect(program.classDefinitions().size() == 2, "two classes");
  const auto& target = static_cast<const l3::classy::Class&>(*program.classDefinitions()[0]);
  const auto& caller = static_cast<const l3::classy::Class&>(*program.classDefinitions()[1]);
  expect(target.className() == "M.C", "class definition is qualified with module name");
  expect(caller.className() == "K.D", "second class is K.D");

  const auto& make =
      static_cast<const l3::classy::Method&>(*caller.methodDefinitions().front());
  expect(make.expression()->kind() == l3::classy::NEW, "make body is new");
  expect(static_cast<const l3::classy::New&>(*make.expression()).classOf() == "M.C",
      "imported class C reference in method is renamed to M.C");

  expect(program.declarations().size() == 3, "three body declarations remain");
  const auto& declaration = static_cast<const l3::classy::Declaration&>(*program.declarations()[0]);
  expect(static_cast<const l3::classy::New&>(*declaration.expression()).classOf() == "K.D",
      "new D in body is renamed to K.D");
  expect(program.expression()->kind() == l3::classy::METHOD_CALL, "tail expression is a method call");

  expectValid(program);
}

void testShadowing() {
  /* Both M and K export C; K uses its own C, and body imports M then K so K shadows M. */
  const l3::classy::Program program = linkOf(
      "((module M (class C ()))"
      " (module K (import M) (class C (f) (method m (x) (new C (x)))))"
      " (import M)"
      " (import K)"
      " (new C ()))");

  const auto& first = static_cast<const l3::classy::Class&>(*program.classDefinitions()[0]);
  const auto& second = static_cast<const l3::classy::Class&>(*program.classDefinitions()[1]);
  expect(first.className() == "M.C" && second.className() == "K.C", "same-named classes are each fully qualified");

  const auto& method = static_cast<const l3::classy::Method&>(*second.methodDefinitions().front());
  expect(static_cast<const l3::classy::New&>(*method.expression()).classOf() == "K.C",
      "local class shadows imported class of same name");

  expect(program.expression()->kind() == l3::classy::NEW, "body tail expression is new");
  expect(static_cast<const l3::classy::New&>(*program.expression()).classOf() == "K.C",
      "later import K shadows earlier import M in body");

  expectValid(program);
}

void testBodyOnly() {
  /* System with no imports: linking carries class and body over directly. */
  const l3::classy::Program program = linkOf("((module M (class C ())) (def x 1.0) x)");
  expect(program.classDefinitions().size() == 1, "one class");
  expect(program.declarations().size() == 1, "one declaration");
  expect(program.expression()->kind() == l3::classy::VAR, "tail expression is a variable");
  expectValid(program);
}

}

int main() {
  try {
    testQualifiedNames();
    testShadowing();
    testBodyOnly();
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 1;
  }
  std::cout << "passed 3 groups, failed 0\n";
  return 0;
}
