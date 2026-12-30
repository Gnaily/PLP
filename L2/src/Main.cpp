/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
// Pipeline: parse -> validate -> run CESK machine.
// Output: "syntax error" on parse failure; quoted undeclared names on validation failure;
// "runtime error" on machine failure; otherwise the numeric result.
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <variant>

#include "ast/AstParser.h"
#include "cesk/Machine.h"
#include "validity/Validity.h"
#include "sexpr/Sparser.h"

namespace {

std::string readAll(std::istream& in) {
  std::string text;
  std::string line;
  while (std::getline(in, line)) text += line + "\n";
  return text;
}

}  // namespace

int main() {
  const std::string source = readAll(std::cin);

  // 1) Syntax
  std::unique_ptr<l2::Program> program;
  try {
    plp::Sparser sparser(source);
    l2::AstParser astParser(sparser.parse());
    program = astParser.parse();
    if (program == nullptr || !astParser.ok()) {
      std::cerr << "syntax error: " << astParser.failure() << "\n";
      std::cout << "syntax error\n";
      return 0;
    }
  } catch (const plp::ParseError& e) {
    std::cerr << "syntax error: " << e.what() << "\n";
    std::cout << "syntax error\n";
    return 0;
  }

  // 2) Validity check. Produces a tree with Error nodes for undeclared references.
  const l2::Program closed = l2::closedProgram(*program);
  const std::vector<std::string> undeclared = l2::undeclaredNames(closed);
  if (!undeclared.empty()) {
    for (const std::string& name : undeclared) {
      std::cout << '"' << name << "\"\n";
    }
    return 0;
  }

  // 3) Run CESK machine.
  const l2::Outcome outcome = l2::runProgram(closed);
  if (const auto* value = std::get_if<double>(&outcome)) {
    std::cout << std::defaultfloat << std::setprecision(6) << *value << "\n";
    return 0;
  }

  std::cerr << "runtime error: " << std::get<l2::Failure>(outcome).message << "\n";
  std::cout << "runtime error\n";
  return 0;
}
