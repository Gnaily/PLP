/* (new ClassName (Variable*)): arguments are variables; the machine copies their current values into fields. */

#if !defined(L3_CLASSY_NEW_H)
#define L3_CLASSY_NEW_H

#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/Expr.h"

namespace l3::classy {

class New : public Expr {
public:
  New(std::string className, std::vector<std::string> arguments)
      : className(std::move(className)), args(std::move(arguments)) {}
  NodeKind kind() const override { return NEW; }

  const std::string& classOf() const { return className; }
  const std::vector<std::string>& arguments() const { return args; }

private:
  std::string className;
  std::vector<std::string> args;
};

}

#endif
