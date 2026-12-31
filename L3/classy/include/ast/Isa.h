/* (Variable isa ClassName) */

#if !defined(L3_CLASSY_ISA_H)
#define L3_CLASSY_ISA_H

#include <string>
#include <utility>

#include "classy/include/ast/Expr.h"

namespace l3::classy {

class Isa : public Expr {
public:
  Isa(std::string target, std::string className)
      : target(std::move(target)), className(std::move(className)) {}
  NodeKind kind() const override { return ISA; }

  const std::string& objectRef() const { return target; }
  const std::string& classOf() const { return className; }

private:
  std::string target;
  std::string className;
};

}

#endif
