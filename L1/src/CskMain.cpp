/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
// Read one Bare Bones S-expression from stdin and print its value.
// Prints "parser error" on parse failure and "run-time error" on machine failure;
// diagnostic details go to stderr.
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <variant>

#include "ast/AstParser.h"
#include "csk/Machine.h"
#include "sexp/Parser.h"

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

  std::unique_ptr<ast::Program> program;
  try {
    plp::Parser parser(source);
    ast::AstParser astParser(parser.parse());
    program = astParser.parse();
    if (program == nullptr || !astParser.ok()) {
      std::cerr << "parser error: " << astParser.failure() << "\n";
      std::cout << "parser error\n";
      return 0;
    }
  } catch (const plp::ParseError& e) {
    std::cerr << "parser error: " << e.what() << "\n";
    std::cout << "parser error\n";
    return 0;
  }

  const csk::Outcome outcome = csk::run(*program);
  if (const auto* value = std::get_if<double>(&outcome)) {
    std::cout << std::defaultfloat << std::setprecision(6) << *value << "\n";
    return 0;
  }

  std::cerr << "run-time error: " << std::get<csk::Failure>(outcome).message << "\n";
  std::cout << "run-time error\n";
  return 0;
}
