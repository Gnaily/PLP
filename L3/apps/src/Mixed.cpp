/* Mixed pipeline (erasure semantics) and its output contract.
 *
 * stdout: syntax error / duplicate module name / bad import / duplicate name error /
 *         undeclared name error / type error / runtime error, or a number/object on
 *         normal termination
 * stderr: human-readable detail (module, class, name, expected vs actual)
 *
 * Pipeline: parse -> erase -> validity (module rules -> mixed rules -> shape rules)
 *           -> type check -> link -> CESK. Erasure runs before validity because the
 * module rules still hold unchanged on ModuleSystem.
 *
 * A REAL-typed body printing `object` is expected: type checking only guarantees typed
 * code, while untyped modules are unchecked. Erasure discards types, exposing lies.
 */
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <variant>

#include "apps/include/Cli.h"
#include "classy/include/ast/AstParser.h"
#include "classy/include/semantics/Machine.h"
#include "classy/include/semantics/Runtime.h"
#include "classy/include/validity/Validity.h"
#include "mixed/include/ast/AstParser.h"
#include "mixed/include/ast/MixedSystem.h"
#include "mixed/include/semantics/Erase.h"
#include "mixed/include/validity/TypeCheck.h"
#include "mixed/include/validity/Validity.h"
#include "module/include/ast/ModuleSystem.h"
#include "module/include/semantics/Linker.h"
#include "module/include/validity/Validity.h"
#include "sexp/include/Parser.h"

using l3::cli::readAll;
using l3::cli::reportDetail;

int main() {
  const std::string source = readAll(std::cin);

  std::unique_ptr<l3::mixed::MixedSystem> system;
  try {
    l3::Parser sparser(source);
    const std::unique_ptr<l3::SimpleSexpr> sexp = sparser.parse();
    l3::mixed::AstParser parser(*sexp);
    system = std::make_unique<l3::mixed::MixedSystem>(parser.parseSystem());
  } catch (const l3::SyntaxError& e) {
    reportDetail("syntax error", e.what());
    return 0;
  }

  l3::module::ModuleSystem erased = l3::mixed::eraseTypes(*system);

  try {
    l3::module::checkSystem(erased);       // Module rules: module names, imports, class duplicates, closedness
    l3::mixed::checkMixedValidity(*system);  // Mixed import structure rules and shape rules
  } catch (const l3::module::DuplicateModuleError& e) {
    reportDetail("duplicate module name", e.what());
    return 0;
  } catch (const l3::mixed::BadImportError& e) {
    reportDetail("bad import", e.what());
    return 0;
  } catch (const l3::module::ImportError& e) {
    reportDetail("import of non-existing module", e.what());
    return 0;
  } catch (const l3::classy::DuplicateNameError& e) {
    reportDetail("duplicate name error", e.what());
    return 0;
  } catch (const l3::classy::UndeclaredNameError& e) {
    reportDetail("undeclared name error", e.what());
    return 0;
  }

  try {
    l3::mixed::checkTypes(*system);
  } catch (const l3::mixed::TypeError& e) {
    reportDetail("type error", e.what());
    return 0;
  }

  const l3::classy::Program program = l3::module::link(erased);
  l3::classy::Machine machine(program);
  const l3::classy::Outcome outcome = machine.run();

  if (const auto* failure = std::get_if<l3::classy::Failure>(&outcome)) {
    reportDetail("runtime error", failure->message);
    return 0;
  }

  const l3::classy::Value& value = std::get<l3::classy::Value>(outcome);
  if (const auto* number = std::get_if<double>(&value)) {
    std::cout << std::defaultfloat << std::setprecision(6) << *number << "\n";
    return 0;
  }

  /* Static type was REAL but the value is an object: untyped code lied, the cost of erasure. */
  std::cout << "object" << "\n";
  return 0;
}
