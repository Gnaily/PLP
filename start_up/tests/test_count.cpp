// Behavior tests for exercise 1: exit code 0 means all passed.
#include <iostream>
#include <memory>
#include <string>

#include "sexp/Counter.h"
#include "sexp/Parser.h"
#include "sexp/SimpleSexpr.h"

namespace {

int g_total = 0;
int g_failed = 0;

std::size_t count(const std::string& src) {
  plp::Parser parser(src);
  const std::unique_ptr<plp::SimpleSexpr> ss = parser.parse();
  return plp::countNames(*ss);
}

void eq(std::size_t actual, std::size_t expected, const std::string& src, int line) {
  ++g_total;
  if (actual != expected) {
    ++g_failed;
    std::cout << "FAIL line " << line << " [" << src << "]: expected " << expected << ", got " << actual
              << "\n";
  }
}

// src must fail to parse, and the error message must contain needle.
void errorCase(const std::string& src, const std::string& needle, int line) {
  ++g_total;
  try {
    count(src);
    ++g_failed;
    std::cout << "FAIL line " << line << " [" << src << "] should have failed\n";
  } catch (const plp::ParseError& e) {
    if (std::string(e.what()).find(needle) == std::string::npos) {
      ++g_failed;
      std::cout << "FAIL line " << line << " [" << src << "]: error [" << e.what() << "] does not contain ["
                << needle << "]\n";
    }
  }
}

void yes(bool cond, const std::string& what, int line) {
  ++g_total;
  if (!cond) {
    ++g_failed;
    std::cout << "FAIL line " << line << ": " << what << "\n";
  }
}

}  // namespace

#define COUNT(src, want) eq(count(src), (want), (src), __LINE__)
#define ERR(src, needle) errorCase((src), (needle), __LINE__)
#define CHECK(cond) yes((cond), #cond, __LINE__)

int main() {
  // counting cases not covered by fixture files in tests/
  COUNT("()", 0);
  COUNT("abc", 1);
  COUNT("(a b c)", 3);
  COUNT("abcdefghijklmnopqrst", 1);   // 20 letters: valid Name
  COUNT("1", 0);
  COUNT("0", 0);
  COUNT("-0.5", 0);
  COUNT("1.0", 0);
  COUNT("1.25", 0);      // two decimal digits; within length limit, still a number by reference behavior
  COUNT("-5.4321", 0);   // same as above
  COUNT("1234.5", 0);    // length 6, still a number (range is approximated by length)

  // definitions
  CHECK(plp::Name::isName("abc"));
  CHECK(plp::Name::isName("aNamezzzzzzzzzzzzzzz"));   // 20 letters
  CHECK(!plp::Name::isName("aNamezzzzzzzzzzzzzzzz")); // 21 letters: too long
  CHECK(!plp::Name::isName(""));
  CHECK(!plp::Name::isName("ab1"));
  CHECK(!plp::Name::isName("1.0"));
  CHECK(!plp::Name::isName("="));
  CHECK(plp::Number::isNumber("-1000.0"));
  CHECK(!plp::Number::isNumber("-1000.00"));

  // errors
  ERR("", "input is empty");
  ERR("(", "missing");
  ERR(")", "unexpected right parenthesis");
  ERR("a b", "more than one S-expression");
  ERR("abc123", "neither Name nor Number");        // Name must be letters only
  ERR("aNamezzzzzzzzzzzzzzzz", "neither Name nor Number"); // 21 letters: too long
  ERR("01", "neither Name nor Number");             // leading zero number / non-letter name
  ERR("+", "neither Name nor Number");
  ERR(".5", "neither Name nor Number");

  std::cout << (g_failed == 0 ? "all passed" : "failed") << ": " << (g_total - g_failed) << "/" << g_total
            << "\n";
  return g_failed == 0 ? 0 : 1;
}
