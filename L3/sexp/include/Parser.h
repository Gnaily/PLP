/**
 * S-expression parser for the reader layer.
 *
 * Structure is determined by parentheses; there is no separate lexer pass.
 */
#if !defined(L3_SEXP_PARSER_H)
#define L3_SEXP_PARSER_H

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>

#include "sexp/include/SimpleSexpr.h"

namespace l3 {

// Grammar-shape error raised by AST parsers; carries a human-readable detail in what().
class SyntaxError : public std::runtime_error {
public:
  explicit SyntaxError(const std::string& message) : std::runtime_error(message) {}
};

// Reader-level parse error; position, line and column are included in what().
class ParseError : public SyntaxError {
public:
  ParseError(std::size_t position, int line, int column, const std::string& message);
};

class Parser {
public:
  explicit Parser(std::string source);

  // The whole input must be exactly one S-expression.
  std::unique_ptr<SimpleSexpr> parse();

private:
  std::unique_ptr<SimpleSexpr> parseDatum();
  std::unique_ptr<Seq> parseSeq();
  std::unique_ptr<SimpleSexpr> parseAtom(const std::string& token);

  std::string nextToken();
  bool hasNextToken();
  void skipWhiteSpace();

  [[noreturn]] void fail(std::size_t position, const std::string& message) const;

  std::string str;
  std::size_t cur_pos = 0;
};

}

#endif
