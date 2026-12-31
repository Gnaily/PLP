/* Unit tests for metrics that cannot be observed through in/out black-box cases.
 *
 * Syntax, validity, runtime outcomes and numerical/object results are covered by
 * the *-in.ss / *-out.ss pairs in this directory. Only continuation (K) stack
 * depth behavior remains here.
 */
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "classy/include/ast/Ast.h"
#include "classy/include/ast/AstParser.h"
#include "classy/include/semantics/Machine.h"
#include "classy/include/validity/Validity.h"
#include "sexp/include/Parser.h"

namespace {

int failures = 0;
int cases = 0;

size_t measureDeepestK(const std::string& source) {
  l3::Parser sparser(source);
  const auto sexp = sparser.parse();
  l3::classy::AstParser astParser(*sexp);
  auto parsed = astParser.parseProgram();
  std::unique_ptr<l3::classy::Program> program(
      static_cast<l3::classy::Program*>(parsed.release()));
  l3::classy::checkValidity(*program);

  l3::classy::Machine machine(*program);
  machine.run();
  return machine.deepestK();
}

/* Builds a chain of length calls; tail selects tail vs non-tail calls. */
std::string chain(size_t length, bool tail) {
  std::string source =
      "((class Node (next) (method step () "
      "   (def target (this --> next))";
  if (tail) {
    source += "(target --> step ())";
  } else {
    source += "(def r (target --> step ())) r";
  }
  source +=
      "))"
      " (class End (n) (method step () (this --> n)))"
      " (def zero 0.0)"
      " (def end (new End (zero)))";
  for (size_t i = 0; i < length; ++i) {
    std::ostringstream name;
    name << "n" << i;
    const std::string previous = i == 0 ? "end" : "n" + std::to_string(i - 1);
    source += " (def " + name.str() + " (new Node (" + previous + ")))";
  }
  source += " (n" + std::to_string(length - 1) + " --> step ()))";
  return source;
}

void expectKDepth(const std::string& name, const std::string& source,
                  std::function<bool(size_t)> accepted) {
  ++cases;
  const size_t depth = measureDeepestK(source);
  if (!accepted(depth)) {
    ++failures;
    std::cout << "K depth mismatch (" << name << "): got " << depth << "\n";
  }
}

}

int main() {
  expectKDepth("tail call chain length 2", chain(2, true), [](size_t depth) { return depth <= 3; });
  expectKDepth("tail call chain length 8 stays constant", chain(8, true),
      [](size_t depth) { return depth <= 3; });
  expectKDepth("non-tail call chain length 2", chain(2, false),
      [](size_t depth) { return depth < 6; });
  expectKDepth("non-tail call chain length 8 grows", chain(8, false),
      [](size_t depth) { return depth >= 8; });

  std::cout << "passed " << (cases - failures) << ", failed " << failures << "\n";
  return failures == 0 ? 0 : 1;
}
