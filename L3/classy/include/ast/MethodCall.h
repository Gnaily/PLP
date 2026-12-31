/* (Variable --> MethodName (Variable*)) */

#if !defined(L3_CLASSY_METHOD_CALL_H)
#define L3_CLASSY_METHOD_CALL_H

#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/Expr.h"

namespace l3::classy {

class MethodCall : public Expr {
public:
  MethodCall(std::string target, std::string method, std::vector<std::string> arguments)
      : target(std::move(target)), method(std::move(method)), args(std::move(arguments)) {}
  NodeKind kind() const override { return METHOD_CALL; }

  const std::string& objectRef() const { return target; }
  const std::string& methodName() const { return method; }
  const std::vector<std::string>& arguments() const { return args; }

private:
  std::string target;
  std::string method;
  std::vector<std::string> args;
};

}

#endif
