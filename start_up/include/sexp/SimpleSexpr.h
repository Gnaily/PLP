/**
 * @author yangliang
 * @copyright Copyright (c) 2025 yangliang All rights reserved.
 */
/**
 * S-expression: one class per production.
 *
 *   sexpr ::= name | number | "(" { sexpr } ")"
 *
 * There are only two atom kinds: Name and Number. A token that is neither
 * Name nor Number is a parse error, matching the reference implementation
 * (Gnaily/PLP/start_up).
 */
#if !defined(START_UP_SIMPLE_SEXPR_H)
#define START_UP_SIMPLE_SEXPR_H

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace plp {

enum Type { NAME = 1, NUMBER = 2, SEQ = 3 };

class SimpleSexpr {
public:
  virtual int type() const = 0;
  virtual ~SimpleSexpr() = default;
};

/* A Name is a non-empty sequence of at most 20 alphabetic letters. */
class Name : public SimpleSexpr {
public:
  explicit Name(std::string text) : name(std::move(text)) {}

  int type() const override { return NAME; }
  const std::string& value() const { return name; }

  static bool isName(std::string_view str);

private:
  static bool isLetter(char ch);

  std::string name;
};

/* A Number is a double between -1000.0 and +1000.0, with at most one digit
 * to the right of the decimal period. Following the reference implementation,
 * range is approximated by length (at most 7 chars total, at most 6 after the
 * sign), and leading zeros are rejected.
 */
class Number : public SimpleSexpr {
public:
  explicit Number(double value) : num(value) {}

  int type() const override { return NUMBER; }
  double value() const { return num; }

  static bool isNumber(std::string_view str);

private:
  static bool isDigit(char ch);
  static bool isDigitSeq(std::string_view str);

  double num;
};

/* ( S-expression ... S-expression ) */
class Seq : public SimpleSexpr {
public:
  int type() const override { return SEQ; }

  void add(std::unique_ptr<SimpleSexpr> ss) { list.push_back(std::move(ss)); }
  const std::vector<std::unique_ptr<SimpleSexpr>>& items() const { return list; }

private:
  std::vector<std::unique_ptr<SimpleSexpr>> list;
};

}  // namespace plp

#endif
