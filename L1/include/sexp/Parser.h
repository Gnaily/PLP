/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Parser: source text -> S-expression.
 *
 * Structure is determined only by parentheses, so there is no separate lexer:
 * nextToken yields only parentheses or a run of non-whitespace characters.
 */
#if !defined(L1_SEXP_PARSER_H)
#define L1_SEXP_PARSER_H

#include <memory>
#include <stdexcept>
#include <string>

#include "sexp/SimpleSexpr.h"

namespace plp {

// Error position is encoded in what(); no extra fields.
class ParseError : public std::runtime_error {
public:
  ParseError(int position, int line, int column, const std::string& message);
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

  [[noreturn]] void fail(int position, const std::string& message) const;

  std::string str;
  int cur_pos = 0;
};

}  // namespace plp

#endif
