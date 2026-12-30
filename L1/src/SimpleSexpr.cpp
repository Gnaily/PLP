/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "sexp/SimpleSexpr.h"

namespace plp {

// A symbol is non-empty, has no whitespace or parentheses, and is not a Number.
// Keywords and operators are plain names at this layer.
bool Name::isName(std::string_view str) {
  if (str.empty()) {
    return false;
  }

  for (char ch : str) {
    if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '(' || ch == ')') {
      return false;
    }
  }
  return !Number::isNumber(str);
}

bool Number::isDigit(char ch) { return ch >= '0' && ch <= '9'; }

bool Number::isDigitSeq(std::string_view str) {
  if (str.empty()) {
    return false;
  }

  for (char ch : str) {
    if (!isDigit(ch)) {
      return false;
    }
  }
  return true;
}

bool Number::isNumber(std::string_view str) {
  if (str.empty() || str.size() > 7) {
    return false;
  }

  if (str[0] == '+' || str[0] == '-') {
    str.remove_prefix(1);
    if (str.size() > 6) {
      return false;  // longest signed form is "+1000.0"
    }
  }

  std::size_t i = 0;
  while (i < str.size() && isDigit(str[i])) ++i;
  if (i == 0) {
    return false;  // digits required before '.': ".5" is not a number
  }
  if (i > 1 && str[0] == '0') {
    return false;  // no leading zeros: "01" is not a number
  }
  if (i == str.size()) {
    return true;
  }
  if (str[i] != '.') {
    return false;
  }
  return isDigitSeq(str.substr(i + 1));
}

}  // namespace plp
