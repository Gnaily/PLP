/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * S-expression data model: one class per production.
 *
 *   sexpr  ::= name | number | "(" { sexpr } ")"
 *
 * Atoms are Name or Number. Any other token is a parse error.
 */
#if !defined(L2_SEXPR_SIMPLE_SEXPR_H)
#define L2_SEXPR_SIMPLE_SEXPR_H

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

/* A Name is a non-empty token that is not a Number. Keywords and variables are
 * not distinguished at this layer. */
class Name : public SimpleSexpr {
public:
  explicit Name(std::string text) : name(std::move(text)) {}

  int type() const override { return NAME; }
  const std::string& value() const { return name; }

  static bool isName(std::string_view str);

private:
  std::string name;
};

/* A Number is a double in [-1000.0, +1000.0] with at most one digit after
 * the decimal point. The implementation checks the accepted literal shape. */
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
