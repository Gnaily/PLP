#if !defined(L3_CLASSY_VAR_H)
#define L3_CLASSY_VAR_H

#include <string>
#include <utility>

#include "classy/include/ast/Expr.h"

namespace l3::classy {

class Var : public Expr {
public:
  explicit Var(std::string name) : name(std::move(name)) {}
  NodeKind kind() const override { return VAR; }

  const std::string& value() const { return name; }

private:
  std::string name;
};

}

#endif
