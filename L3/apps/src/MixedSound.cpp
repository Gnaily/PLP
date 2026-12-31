/* Typed Racket pipeline (proxy semantics).
 *
 * stdout verdict order: syntax error -> duplicate module name -> bad import ->
 *        duplicate name error -> undeclared name error -> type error -> runtime error;
 * normal termination prints a number.
 *
 * Pipeline: parse -> validity -> type check -> sound link (synthesis -> typed classes
 *           -> rename/unwrap) -> proxy CESK.
 *
 * Syntax, validity and type checking are shared with the erasure pipeline in Mixed.cpp.
 * Only the last two steps differ: erase types vs compile types into runtime proxies.
 *
 * Ordering: bad import must precede duplicate name error, while module name rules run
 * in checkSystem. checkSystem runs first and its errors are deferred until the mixed
 * structural checks pass.
 */
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <variant>

#include "apps/include/Cli.h"
#include "classy/include/ast/AstParser.h"
#include "classy/include/validity/Validity.h"
#include "mixed/include/ast/AstParser.h"
#include "mixed/include/ast/MixedSystem.h"
#include "mixed/include/semantics/Erase.h"
#include "mixed/include/semantics/Proxy.h"
#include "mixed/include/semantics/ProxyMachine.h"
#include "mixed/include/semantics/SoundLink.h"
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

  const l3::module::ModuleSystem erased = l3::mixed::eraseTypes(*system);

  std::string deferredVerdict;
  std::string deferredDetail;
  try {
    l3::module::checkSystem(erased);
  } catch (const l3::module::DuplicateModuleError& e) {
    reportDetail("duplicate module name", e.what());
    return 0;
  } catch (const l3::classy::DuplicateNameError& e) {
    deferredVerdict = "duplicate name error";
    deferredDetail = e.what();
  } catch (const l3::classy::UndeclaredNameError& e) {
    deferredVerdict = "undeclared name error";
    deferredDetail = e.what();
  } catch (const l3::module::ImportError& e) {
    deferredVerdict = "import of non-existing module";
    deferredDetail = e.what();
  }

  try {
    l3::mixed::checkMixedValidity(*system);
  } catch (const l3::mixed::BadImportError& e) {
    reportDetail("bad import", e.what());
    return 0;
  }

  if (!deferredVerdict.empty()) {
    reportDetail(deferredVerdict, deferredDetail);
    return 0;
  }

  try {
    l3::mixed::checkTypes(*system);
  } catch (const l3::mixed::TypeError& e) {
    reportDetail("type error", e.what());
    return 0;
  }

  const l3::mixed::SoundProgram linked = l3::mixed::soundLink(*system);
  l3::mixed::Machine machine(linked);
  const l3::mixed::Outcome outcome = machine.run();

  if (const auto* failure = std::get_if<l3::mixed::Failure>(&outcome)) {
    reportDetail("runtime error", failure->message);
    return 0;
  }

  const l3::mixed::Value& value = std::get<l3::mixed::Value>(outcome);
  if (const auto* number = std::get_if<double>(&value)) {
    std::cout << std::defaultfloat << std::setprecision(6) << *number << "\n";
    return 0;
  }

  /* Typed body interacts with objects through proxies and conform checks, so the final value should be a number. Printing an object here means a proxy path leaked. */
  std::cout << "object" << "\n";
  return 0;
}
