#include "mixed/include/semantics/Proxy.h"

#include <memory>
#include <optional>

namespace l3::mixed {

const Type* Proxy::fieldType(const std::string& field) const {
  const FieldType* found = typ->field(field);
  return found == nullptr ? nullptr : &found->type;
}

const MethodType* Proxy::methodType(const std::string& method) const {
  return typ->method(method);
}

bool isNumber(const Value& value) { return std::holds_alternative<double>(value); }
bool isObject(const Value& value) { return std::holds_alternative<l3::classy::ObjectRef>(value); }
bool isProxy(const Value& value) { return std::holds_alternative<ProxyRef>(value); }

const l3::classy::ObjectRef& objectOf(const Value& value) { return std::get<l3::classy::ObjectRef>(value); }
const ProxyRef& proxyOf(const Value& value) { return std::get<ProxyRef>(value); }

const l3::classy::ObjectRef& unwrap(const Value& value) {
  if (const auto* proxy = std::get_if<ProxyRef>(&value)) {
    return (*proxy)->object();
  }
  return std::get<l3::classy::ObjectRef>(value);
}

bool instanceOf(const Value& value, const std::string& className) {
  if (isNumber(value)) {
    return false;
  }
  return unwrap(value)->classOf() == className;
}

std::optional<Value> conform(const Value& value, const Type& type) {
  if (type.isReal()) {
    if (isNumber(value)) {
      return value;
    }
    return std::nullopt;
  }

  if (type.isShape()) {
    if (isNumber(value)) {
      return std::nullopt;
    }
    if (isProxy(value)) {
      /* Proxy + Shape: compare carried type by equality. This is the only runtime type comparison. */
      const Shape& carried = proxyOf(value)->shape();
      if (equalShapes(carried, type.shape())) {
        return value;
      }
      return std::nullopt;
    }
    /* Object + Shape: wrap the object into a proxy. */
    return Value{std::make_shared<const Proxy>(objectOf(value), type.sharedShape())};
  }

  /* Union: only a proxy can conform, by matching either branch; numbers/objects never guess a branch. */
  if (!isProxy(value)) {
    return std::nullopt;
  }
  if (const auto left = conform(value, type.leftBranch())) {
    return left;
  }
  return conform(value, type.rightBranch());
}

}
