/* Classy command-line entry point.
 *
 * Output contract:
 *   stdout: syntax error / duplicate name error / undeclared name error / runtime error,
 *           or a number (or "object") on normal termination.
 *   stderr: human-readable error details.
 *
 * Pipeline: parse -> checkValidity -> CESK machine.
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
#include "sexp/include/Parser.h"

using l3::cli::readAll;
using l3::cli::reportDetail;

int main() {
  const std::string source = readAll(std::cin);

  std::unique_ptr<l3::classy::Program> program;
  try {
    l3::Parser sparser(source);
    const std::unique_ptr<l3::SimpleSexpr> sexp = sparser.parse();
    l3::classy::AstParser parser(*sexp);
    std::unique_ptr<l3::classy::AstNode> parsed = parser.parseProgram();
    program.reset(static_cast<l3::classy::Program*>(parsed.release()));
  } catch (const l3::SyntaxError& e) {
    reportDetail("syntax error", e.what());
    return 0;
  }

  try {
    l3::classy::checkValidity(*program);
  } catch (const l3::classy::DuplicateNameError& e) {
    reportDetail("duplicate name error", e.what());
    return 0;
  } catch (const l3::classy::UndeclaredNameError& e) {
    reportDetail("undeclared name error", e.what());
    return 0;
  }

  l3::classy::Machine machine(*program);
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
  std::cout << "object\n";
  return 0;
}
