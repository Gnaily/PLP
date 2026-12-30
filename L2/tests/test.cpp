/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
// Unit tests for behaviors not covered by in/out fixtures.
#include <iostream>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "ast/AstParser.h"
#include "cesk/Machine.h"
#include "validity/Validity.h"
#include "sexpr/Sparser.h"

namespace {

int checked = 0;
int failed = 0;

void check(bool ok, const std::string& what) {
  ++checked;
  if (!ok) {
    ++failed;
    std::cout << "FAIL " << what << "\n";
  }
}

struct Parsed {
  std::unique_ptr<l2::Program> program;
  bool ok = false;
};

Parsed parse(const std::string& src) {
  Parsed result;
  try {
    plp::Sparser sparser(src);
    l2::AstParser parser(sparser.parse());
    result.program = parser.parse();
    result.ok = result.program != nullptr && parser.ok();
  } catch (const plp::ParseError&) {
  }
  return result;
}

void testValidityDetails() {
  // undeclared names are reported once, in order of appearance
  Parsed parsed = parse("((def a 1.0) (z = (z + z)) z)");
  check(parsed.ok, "parse program for duplicate-name check");
  if (!parsed.ok) {
    return;
  }
  const l2::Program closed = l2::closedProgram(*parsed.program);
  const std::vector<std::string> names = l2::undeclaredNames(closed);
  check(names == std::vector<std::string>{"z"}, "undeclared name reported once");

  // declaration initializer cannot see later or self declaration
  Parsed p2 = parse("((def x x) x)");
  check(p2.ok, "parse self-reference program");
  if (p2.ok) {
    const l2::Program closed2 = l2::closedProgram(*p2.program);
    check(l2::undeclaredNames(closed2) == std::vector<std::string>{"x"},
          "self reference in initializer is undeclared");
  }
}

void testMachineState() {
  Parsed parsed = parse(
      "((def one 1.0) (def x 1.0)"
      " (if0 (x == x) (block (def x 2.0) (x = (x + one))) (x = 0.0)) x)");
  check(parsed.ok, "parse program for machine-state check");
  if (!parsed.ok) {
    return;
  }
  const l2::Program closed = l2::closedProgram(*parsed.program);

  l2::State state = l2::load(closed);
  check(!l2::isFinal(state), "loaded state is not final");
  check(state.store.empty(), "store is empty after load");

  int steps = 0;
  while (!l2::isFinal(state) && steps < 1000) {
    state = l2::transition(state);
    ++steps;
  }
  check(steps < 1000, "machine reaches final state in bounded steps");
  check(state.store.size() == 3, "each binding gets its own location");

  const l2::Outcome outcome = l2::unload(state);
  const auto* value = std::get_if<double>(&outcome);
  check(value != nullptr && *value == 1.0, "unload returns final value");
}

}  // namespace

int main() {
  testValidityDetails();
  testMachineState();
  std::cout << "pass " << (checked - failed) << ", fail " << failed << "\n";
  return failed == 0 ? 0 : 1;
}
