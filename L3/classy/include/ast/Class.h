#if !defined(L3_CLASSY_CLASS_H)
#define L3_CLASSY_CLASS_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "classy/include/ast/AstNode.h"

namespace l3::classy {

class Class : public AstNode {
public:
  Class(std::string name, std::vector<std::string> fields, std::vector<NodePtr> methods)
      : name(std::move(name)), fields(std::move(fields)), methods(std::move(methods)) {}
  NodeKind kind() const override { return CLASS; }

  const std::string& className() const { return name; }
  const std::vector<std::string>& fieldNames() const { return fields; }
  const std::vector<NodePtr>& methodDefinitions() const { return methods; }

private:
  std::string name;
  std::vector<std::string> fields;
  std::vector<NodePtr> methods;
};

}

#endif
