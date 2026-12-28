/**
 * @author yangliang
 * @copyright Copyright (c) 2025 yangliang All rights reserved.
 */
/**
 * Count - exercise 1: read one S-expression from stdin and write its Name count to stdout.
 */
#include <iostream>
#include <memory>
#include <string>

#include "sexp/Counter.h"
#include "sexp/Parser.h"
#include "sexp/SimpleSexpr.h"

int main(int argc, char const*[]) {
  if (argc > 1) {
    std::cerr << "usage: Count < input.ss\n";
    return 2;
  }

  std::string input;
  std::string line;
  while (std::getline(std::cin, line)) input.append(line).append("\n");

  try {
    plp::Parser parser(input);
    const std::unique_ptr<plp::SimpleSexpr> ss = parser.parse();
    std::cout << plp::countNames(*ss) << "\n";
  } catch (const plp::ParseError& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
  return 0;
}
