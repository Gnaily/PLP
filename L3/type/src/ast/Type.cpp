#include "type/include/ast/Type.h"

namespace l3::type {
namespace {

bool equalTypesHelper(const Type& left, const Type& right);

bool sameFields(const std::vector<FieldType>& left, const std::vector<FieldType>& right) {
  if (left.size() != right.size()) {
    return false;
  }
  for (std::size_t index = 0; index < left.size(); ++index) {
    if (left[index].name != right[index].name) {
      return false;
    }
    if (!equalTypesHelper(left[index].type, right[index].type)) {
      return false;
    }
  }
  return true;
}

bool sameMethod(const MethodType& left, const MethodType& right) {
  if (left.params.size() != right.params.size()) {
    return false;
  }
  for (std::size_t index = 0; index < left.params.size(); ++index) {
    if (!equalTypesHelper(left.params[index], right.params[index])) {
      return false;
    }
  }
  return equalTypesHelper(left.ret, right.ret);
}

/* Method order is ignored for type equality; compare names as a set. */
bool sameMethods(const std::vector<MethodType>& left, const std::vector<MethodType>& right) {
  if (left.size() != right.size()) {
    return false;
  }
  for (const MethodType& each : left) {
    bool found = false;
    for (const MethodType& candidate : right) {
      if (candidate.name != each.name) {
        continue;
      }
      if (!sameMethod(each, candidate)) {
        return false;
      }
      found = true;
      break;
    }
    if (!found) {
      return false;
    }
  }
  return true;
}

bool equalTypesHelper(const Type& left, const Type& right) {
  if (left.isReal() || right.isReal()) {
    return left.isReal() && right.isReal();
  }
  return equalShapes(left.shape(), right.shape());
}

}

const Shape& Type::shape() const { return *shapeType; }

const FieldType* Shape::field(const std::string& name) const {
  for (const FieldType& candidate : fields) {
    if (candidate.name == name) {
      return &candidate;
    }
  }
  return nullptr;
}

const MethodType* Shape::method(const std::string& name) const {
  for (const MethodType& candidate : methods) {
    if (candidate.name == name) {
      return &candidate;
    }
  }
  return nullptr;
}

bool equalTypes(const Type& left, const Type& right) { return equalTypesHelper(left, right); }

bool equalShapes(const Shape& left, const Shape& right) {
  return sameFields(left.fieldTypes(), right.fieldTypes()) &&
      sameMethods(left.methodTypes(), right.methodTypes());
}

}
