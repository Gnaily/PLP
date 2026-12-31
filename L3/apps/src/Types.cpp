/* Types command-line entry point.
 *
 * Output contract:
 *   stdout: syntax error / duplicate module name / import of non-existing module
 *           / duplicate name error / undeclared name error / type error / runtime error,
 *           or a number on normal termination.
 *   stderr: human-readable error details.
 *
 * Pipeline: parse -> erase -> checkSystem (Module rules) -> checkShapes -> checkTypes -> link -> CESK.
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
#include "module/include/ast/ModuleSystem.h"
#include "module/include/semantics/Linker.h"
#include "module/include/validity/Validity.h"
#include "sexp/include/Parser.h"
#include "type/include/ast/AstParser.h"
#include "type/include/ast/TypedSystem.h"
#include "type/include/semantics/Erase.h"
#include "type/include/validity/TypeCheck.h"
#include "type/include/validity/Validity.h"

using l3::cli::readAll;
using l3::cli::reportDetail;

int main() {
  const std::string source = readAll(std::cin);

  std::unique_ptr<l3::type::TypedSystem> system;
  try {
    l3::Parser sparser(source);
    const std::unique_ptr<l3::SimpleSexpr> sexp = sparser.parse();
    l3::type::AstParser parser(*sexp);
    system = std::make_unique<l3::type::TypedSystem>(parser.parseSystem());
  } catch (const l3::SyntaxError& e) {
    reportDetail("syntax error", e.what());
    return 0;
  }

  l3::module::ModuleSystem erased = l3::type::eraseTypes(*system);

  try {
    l3::module::checkSystem(erased);
    l3::type::checkShapes(*system);
  } catch (const l3::module::DuplicateModuleError& e) {
    reportDetail("duplicate module name", e.what());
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
    l3::type::checkTypes(*system);
  } catch (const l3::type::TypeError& e) {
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
  reportDetail("runtime error", "system body produced an object");
  return 0;
}
