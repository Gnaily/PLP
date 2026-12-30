/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "sexp/Parser.h"

#include <cstdlib>

namespace plp {
namespace {

// Only these four characters are treated as whitespace.
bool isBlank(char ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'; }

bool isParen(char ch) { return ch == '(' || ch == ')'; }

}  // namespace

ParseError::ParseError(int position, int line, int column, const std::string& message)
    : std::runtime_error("line " + std::to_string(line) + ", column " + std::to_string(column) +
                         " (offset " + std::to_string(position) + "): " + message) {}

Parser::Parser(std::string source) : str(std::move(source)) {}

std::unique_ptr<SimpleSexpr> Parser::parse() {
  if (!hasNextToken()) {
    fail(0, "empty input");
  }

  std::unique_ptr<SimpleSexpr> ss = parseDatum();
  if (hasNextToken()) {
    fail(cur_pos, "more than one S-expression in input");
  }
  return ss;
}

std::unique_ptr<SimpleSexpr> Parser::parseDatum() {
  const int start = cur_pos;
  const std::string token = nextToken();

  if (token.empty()) {
    fail(start, "missing S-expression");
  }
  if (token == "(") {
    return parseSeq();
  }
  if (token == ")") {
    fail(start, "unexpected right parenthesis");
  }
  return parseAtom(token);
}

std::unique_ptr<Seq> Parser::parseSeq() {
  std::unique_ptr<Seq> seq = std::make_unique<Seq>();
  for (;;) {
    if (!hasNextToken()) {
      fail(cur_pos, "missing ')' for '('");
    }

    const std::string token = nextToken();
    if (token == ")") {
      return seq;
    }
    if (token == "(") {
      seq->add(parseSeq());
      continue;
    }
    seq->add(parseAtom(token));
  }
}

std::unique_ptr<SimpleSexpr> Parser::parseAtom(const std::string& token) {
  if (Name::isName(token)) {
    return std::make_unique<Name>(token);
  }
  if (Number::isNumber(token)) {
    return std::make_unique<Number>(std::strtod(token.c_str(), nullptr));
  }
  fail(cur_pos - static_cast<int>(token.size()), "neither Name nor Number: " + token);
}

std::string Parser::nextToken() {
  skipWhiteSpace();
  if (cur_pos >= static_cast<int>(str.size())) {
    return "";
  }

  const int start = cur_pos;
  if (isParen(str[cur_pos])) {
    ++cur_pos;
    return str.substr(start, 1);
  }
  while (cur_pos < static_cast<int>(str.size()) && !isBlank(str[cur_pos]) && !isParen(str[cur_pos])) {
    ++cur_pos;
  }
  return str.substr(start, cur_pos - start);
}

bool Parser::hasNextToken() {
  skipWhiteSpace();
  return cur_pos < static_cast<int>(str.size());
}

void Parser::skipWhiteSpace() {
  while (cur_pos < static_cast<int>(str.size()) && isBlank(str[cur_pos])) ++cur_pos;
}

void Parser::fail(int position, const std::string& message) const {
  int line = 1;
  int column = 1;
  for (int i = 0; i < position && i < static_cast<int>(str.size()); ++i) {
    if (str[i] == '\n') {
      ++line;
      column = 1;
    } else {
      ++column;
    }
  }
  throw ParseError(position, line, column, message);
}

}  // namespace plp
