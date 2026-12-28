/**
 * @author yangliang
 * @copyright Copyright (c) 2025 yangliang All rights reserved.
 */
#include "sexp/SimpleSexpr.h"

namespace plp {

// A Name is a non-empty sequence of at most 20 alphabetic letters.
bool Name::isLetter(char ch) {
  return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

bool Name::isName(std::string_view str) {
  if (str.empty() || str.size() > 20) return false;

  for (char ch : str) {
    if (!isLetter(ch)) return false;
  }
  return true;
}

bool Number::isDigit(char ch) { return ch >= '0' && ch <= '9'; }

bool Number::isDigitSeq(std::string_view str) {
  if (str.empty()) return false;

  for (char ch : str) {
    if (!isDigit(ch)) return false;
  }
  return true;
}

bool Number::isNumber(std::string_view str) {
  if (str.empty() || str.size() > 7) return false;

  if (str[0] == '+' || str[0] == '-') {
    str.remove_prefix(1);
    if (str.size() > 6) return false;  // longest accepted form: "+1000.0"
  }

  std::size_t i = 0;
  while (i < str.size() && isDigit(str[i])) ++i;
  if (i == 0) return false;                 // there must be digits before ".": ".5" is not a number
  if (i > 1 && str[0] == '0') return false;  // reject leading zeros: "01" is not a number
  if (i == str.size()) return true;          // plain integer: "1", "12345"
  if (str[i] != '.') return false;
  return isDigitSeq(str.substr(i + 1));      // "1.0", "-0.5", "1.25"
}

}  // namespace plp
