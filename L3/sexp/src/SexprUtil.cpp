#include "sexp/include/SexprUtil.h"

#include <memory>
#include <string>

#include "sexp/include/Parser.h"

namespace l3 {

const Seq& asSeq(const SimpleSexpr& item, const std::string& place) {
  if (item.type() != SEQ) {
    throw SyntaxError(place + ": expected a parenthesized sequence");
  }
  return static_cast<const Seq&>(item);
}

const std::string& nameAt(const Seq& item, std::size_t index, const std::string& place) {
  if (index >= item.items().size()) {
    throw SyntaxError(place + ": too few arguments");
  }
  const SimpleSexpr& token = *item.items()[index];
  if (token.type() != NAME) {
    throw SyntaxError(place + ": item " + std::to_string(index + 1) + " must be a name");
  }
  return static_cast<const Name&>(token).value();
}

bool isForm(const SimpleSexpr& item, const char* head) {
  if (item.type() != SEQ) {
    return false;
  }
  const Seq& seq = static_cast<const Seq&>(item);
  if (seq.items().empty()) {
    return false;
  }
  const SimpleSexpr& first = *seq.items().front();
  return first.type() == NAME && static_cast<const Name&>(first).value() == head;
}

std::unique_ptr<SimpleSexpr> cloneSexpr(const SimpleSexpr& item) {
  if (item.type() == NAME) {
    return std::make_unique<Name>(static_cast<const Name&>(item).value());
  }
  if (item.type() == NUMBER) {
    return std::make_unique<Number>(static_cast<const Number&>(item).value());
  }
  auto copy = std::make_unique<Seq>();
  for (const auto& each : static_cast<const Seq&>(item).items()) {
    copy->add(cloneSexpr(*each));
  }
  return copy;
}

}
