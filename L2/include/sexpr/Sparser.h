/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * S-expression parser for the reader layer.
 *
 * Structure is determined by parentheses. nextToken yields parentheses and non-whitespace tokens.
 */
#if !defined(L2_SEXPR_SPARSER_H)
#define L2_SEXPR_SPARSER_H

#include <memory>
#include <stdexcept>
#include <string>

#include "sexpr/SimpleSexpr.h"

namespace plp {

// Parse error; position is included in what().
class ParseError : public std::runtime_error {
public:
  ParseError(int position, int line, int column, const std::string& message);
};

class Sparser {
public:
  explicit Sparser(std::string source);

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
