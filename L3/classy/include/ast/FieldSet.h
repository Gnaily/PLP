/* (Variable --> FieldName = Expression): effectful, no result; a statement. */

#if !defined(L3_CLASSY_FIELD_SET_H)
#define L3_CLASSY_FIELD_SET_H

#include <memory>
#include <string>
#include <utility>

#include "classy/include/ast/Stmt.h"

namespace l3::classy {

class FieldSet : public Stmt {
public:
  FieldSet(std::string target, std::string field, NodePtr expr)
      : target(std::move(target)), field(std::move(field)), expr(std::move(expr)) {}
  NodeKind kind() const override { return FIELD_SET; }

  const std::string& objectRef() const { return target; }
  const std::string& fieldName() const { return field; }
  const NodePtr& expression() const { return expr; }

private:
  std::string target;
  std::string field;
  NodePtr expr;
};

}

#endif
