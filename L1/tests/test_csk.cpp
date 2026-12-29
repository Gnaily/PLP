/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
// Unit checks for behavior that *-in.ss/*-out.ss cannot observe directly:
// numeric predicates, layer-specific lexical rules, AST reuse, and CSK registers.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <variant>

#include "ast/AstParser.h"
#include "csk/Machine.h"
#include "csk/Numbers.h"
#include "sexp/Parser.h"

namespace {

int failed = 0;
int checked = 0;

void check(bool ok, const std::string& what) {
  ++checked;
  if (!ok) {
    ++failed;
    std::cerr << "FAIL: " << what << "\n";
  }
}

std::unique_ptr<ast::Program> parseProgram(const std::string& source) {
  plp::Parser parser(source);
  ast::AstParser astParser(parser.parse());
  return astParser.parse();
}

}  // namespace

int main() {
  // Epsilon boundary and NaN inputs are not expressible with source literals.
  check(csk::areBasicallyEqual(0.0, 0.0), "0.0 basically equals 0.0");
  check(csk::areBasicallyEqual(-0.0, 0.0), "-0.0 basically equals 0.0");
  check(csk::areBasicallyEqual(0.0, 5e-10), "difference below epsilon");
  check(!csk::areBasicallyEqual(0.0, 1e-9), "difference equal to epsilon is not equal");
  check(!csk::areBasicallyEqual(std::nan(""), std::nan("")), "NaN is not basically equal to NaN");

  // Decimal-place predicate and sexp-layer permissiveness are layer contracts.
  check(plp::Number::isNumber("1.25"), "sexp layer accepts two decimal digits");
  check(ast::hasAtMostOneDecimalDigit(1.0), "1.0 has at most one decimal digit");
  check(ast::hasAtMostOneDecimalDigit(0.1), "0.1 has at most one decimal digit");
  check(ast::hasAtMostOneDecimalDigit(-0.5), "-0.5 has at most one decimal digit");
  check(!ast::hasAtMostOneDecimalDigit(1.25), "1.25 has more than one decimal digit");

  // Running the same AST twice must not leak state between runs.
  std::unique_ptr<ast::Program> program =
      parseProgram("((x = 1.0) (x = 0.0) (if0 x (x = 1.0) (x = 2.0)) x)");
  check(program != nullptr && program->kind() == ast::PROGRAM, "program parses");
  if (program != nullptr) {
    const csk::Outcome first = csk::run(*program);
    const csk::Outcome second = csk::run(*program);
    const bool bothValues =
        std::holds_alternative<double>(first) && std::holds_alternative<double>(second);
    check(bothValues && std::get<double>(first) == 1.0 && std::get<double>(second) == 1.0,
          "same AST can run twice with identical results");
  }

  // C/S/K register contents across steps are internal to the machine.
  std::unique_ptr<ast::Program> small = parseProgram("((x = 1.0) x)");
  check(small != nullptr, "step-by-step program parses");
  if (small != nullptr) {
    csk::IntermediateState state = csk::InitialState(*small).start();
    check(std::holds_alternative<csk::Search>(state.control()), "initial C is search");
    check(state.store().empty(), "initial S is empty");
    check(state.kont().hasStatement(), "initial K has a statement");

    state = state.step();
    check(std::holds_alternative<const ast::Expr*>(state.control()), "search puts RHS in C");
    check(state.kont().hasStatement(), "statement stays in K during evaluation");

    state = state.step();
    check(std::holds_alternative<double>(state.control()), "evaluation puts number in C");

    state = state.step();
    check(state.store().at("x") == 1.0, "landing writes store");
    check(!state.kont().hasStatement(), "assignment is popped from K");

    state = state.step().step();
    check(state.isFinal(), "value with empty K is final");
    if (state.isFinal()) {
      const csk::Outcome outcome = state.settle().outcome();
      check(std::holds_alternative<double>(outcome) && std::get<double>(outcome) == 1.0,
            "final outcome is 1.0");
    }
  }

  std::cout << "checked " << checked << ", failed " << failed << "\n";
  return failed == 0 ? 0 : 1;
}
