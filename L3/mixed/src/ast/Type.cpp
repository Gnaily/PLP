#include "mixed/include/ast/Type.h"

namespace l3::mixed {
namespace {

bool sameFields(const std::vector<FieldType>& left, const std::vector<FieldType>& right) {
  if (left.size() != right.size()) {
    return false;
  }
  for (std::size_t index = 0; index < left.size(); ++index) {
    if (left[index].name != right[index].name) {
      return false;
    }
    if (!equalTypes(left[index].type, right[index].type)) {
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
    if (!equalTypes(left.params[index], right.params[index])) {
      return false;
    }
  }
  return equalTypes(left.ret, right.ret);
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

bool equalTypes(const Type& left, const Type& right) {
  if (left.isReal() || right.isReal()) {
    return left.isReal() && right.isReal();
  }

  if (left.isShape() && right.isShape()) {
    return equalShapes(left.shape(), right.shape());
  }

  if (left.isUnion() && right.isUnion()) {
    /* Order-insensitive: branches may match directly or swapped. */
    return (equalTypes(left.leftBranch(), right.leftBranch()) &&
            equalTypes(left.rightBranch(), right.rightBranch())) ||
        (equalTypes(left.leftBranch(), right.rightBranch()) &&
            equalTypes(left.rightBranch(), right.leftBranch()));
  }

  /* Union and Shape are never equal. */
  return false;
}

bool equalShapes(const Shape& left, const Shape& right) {
  return sameFields(left.fieldTypes(), right.fieldTypes()) &&
      sameMethods(left.methodTypes(), right.methodTypes());
}

bool subsumes(const Type& general, const Type& specific) {
  if (equalTypes(general, specific)) {
    return true;
  }
  if (!general.isUnion()) {
    return false;
  }
  /* Only extra case: T1 is a union containing T2 as one of its branches. */
  return equalTypes(general.leftBranch(), specific) || equalTypes(general.rightBranch(), specific);
}

}
