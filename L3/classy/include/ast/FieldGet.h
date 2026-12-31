/* (Variable --> FieldName) */

#if !defined(L3_CLASSY_FIELD_GET_H)
#define L3_CLASSY_FIELD_GET_H

#include <string>
#include <utility>

#include "classy/include/ast/Expr.h"

namespace l3::classy {

class FieldGet : public Expr {
public:
  FieldGet(std::string target, std::string field)
      : target(std::move(target)), field(std::move(field)) {}
  NodeKind kind() const override { return FIELD_GET; }

  const std::string& objectRef() const { return target; }
  const std::string& fieldName() const { return field; }

private:
  std::string target;
  std::string field;
};

}

#endif
