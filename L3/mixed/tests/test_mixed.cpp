/* Unit tests for standalone judgments and AST transformations.
 *
 * Only equalTypes / subsumes / splitType and eraseTypes AST structure remain here.
 * Parser boundaries and validity/type/runtime outcomes are covered by the
 * *-in.ss / *-out.ss pairs run through the command-line binaries.
 * Returns non-zero on failure.
 */
#include <iostream>
#include <memory>
#include <string>

#include "classy/include/ast/AstParser.h"
#include "mixed/include/ast/AstParser.h"
#include "mixed/include/ast/Type.h"
#include "mixed/include/semantics/Erase.h"
#include "mixed/include/validity/TypeCheck.h"
#include "sexp/include/Parser.h"

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
  if (!ok) {
    std::cerr << "failed: " << what << "\n";
    ++failures;
  }
}

using l3::mixed::FieldType;
using l3::mixed::MethodType;
using l3::mixed::Shape;
using l3::mixed::Type;

std::shared_ptr<const Shape> fieldShape(const std::string& name) {
  std::vector<FieldType> fields;
  fields.push_back(FieldType{name, Type()});
  return std::make_shared<const Shape>(std::move(fields), std::vector<MethodType>{});
}

std::shared_ptr<const Shape> methodShape(const std::string& name) {
  std::vector<MethodType> methods;
  MethodType signature;
  signature.name = name;
  signature.ret = Type();
  methods.push_back(std::move(signature));
  return std::make_shared<const Shape>(std::vector<FieldType>{}, std::move(methods));
}

void checkTypeJudgments() {
  const Type degrees(fieldShape("degrees"));
  const Type kelvins(fieldShape("kelvins"));
  const Type unionType(degrees, kelvins);

  /* Ex. 94 */
  check(l3::mixed::equalTypes(unionType, Type(kelvins, degrees)), "union equality ignores branch order");
  check(l3::mixed::equalTypes(Type(), Type()), "REAL equals REAL");
  check(!l3::mixed::equalTypes(unionType, degrees), "union differs from branch");
  check(!l3::mixed::equalTypes(degrees, kelvins), "distinct shapes differ");

  /* Ex. 95 */
  check(l3::mixed::subsumes(unionType, degrees), "union subsumes branch");
  check(!l3::mixed::subsumes(degrees, unionType), "branch does not subsume union");
  check(l3::mixed::subsumes(unionType, Type(kelvins, degrees)), "union subsumes reordered self");
  check(l3::mixed::subsumes(Type(), Type()), "REAL subsumes REAL");
  check(!l3::mixed::subsumes(Type(), degrees), "REAL does not subsume Shape");

  /* Ex. 97 */
  const l3::mixed::Split left = l3::mixed::splitType(unionType, *degrees.sharedShape());
  check(l3::mixed::equalTypes(left.matched, degrees) && l3::mixed::equalTypes(left.rest, kelvins),
        "split by left branch");

  const l3::mixed::Split right = l3::mixed::splitType(unionType, *kelvins.sharedShape());
  check(l3::mixed::equalTypes(right.matched, kelvins) && l3::mixed::equalTypes(right.rest, degrees),
        "split by right branch");

  const std::shared_ptr<const Shape> stranger = methodShape("convert");
  const l3::mixed::Split none = l3::mixed::splitType(unionType, *stranger);
  check(l3::mixed::equalTypes(none.matched, unionType) &&
            l3::mixed::equalTypes(none.rest, unionType),
        "non-branch shape leaves both sides as union");

  const l3::mixed::Split real = l3::mixed::splitType(Type(), *degrees.sharedShape());
  check(real.matched.isReal() && real.rest.isReal(), "REAL splits into REAL and REAL");
}

std::unique_ptr<l3::mixed::MixedSystem> parse(const std::string& source) {
  l3::Parser sparser(source);
  const std::unique_ptr<l3::SimpleSexpr> sexp = sparser.parse();
  l3::mixed::AstParser parser(*sexp);
  return std::make_unique<l3::mixed::MixedSystem>(parser.parseSystem());
}

void checkErasure() {
  const std::string source =
      "((module U (class UC () (method m () 1.0)))"
      " (tmodule T (timport U (() ((m () REAL)))) (class TC () (method n () 1.0)) (() ((n () REAL))))"
      " (import T) (def o (new TC ())) (o --> n ()))";
  const std::unique_ptr<l3::mixed::MixedSystem> system = parse(source);
  const l3::module::ModuleSystem erased = l3::mixed::eraseTypes(*system);

  check(erased.modules().size() == 2, "module count unchanged after erasure");
  check(erased.importSpecs().size() == 1, "body import count unchanged after erasure");
  check(erased.modules()[1].importSpecs().size() == 1, "timport becomes import");
  check(erased.modules()[1].importSpecs()[0].moduleName() == "U", "timport module name preserved");
}

}

int main() {
  checkTypeJudgments();
  checkErasure();

  if (failures != 0) {
    std::cerr << failures << " checks failed\n";
    return 1;
  }
  std::cout << "all passed\n";
  return 0;
}
