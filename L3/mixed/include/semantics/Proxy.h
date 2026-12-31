/**
 * Proxy values and type queries.
 *
 *   Value ::= number | object | proxy
 *
 * A proxy pairs an object with its class type; it is immutable and shared via
 * shared_ptr<const Proxy>. Proxies hold a Shape, not a union: class types come from
 * tmodule Shapes, while unions appear inside fields, parameters and returns.
 *
 * instanceOf unwraps proxies before checking class membership.
 * conform(value, type) returns a conforming value or nullopt: numbers pass through,
 * objects get wrapped in proxies, proxies must match the expected type. Unions are not
 * guessed at runtime; callers pass proxies for union-typed slots.
 */
#if !defined(L3_MIXED_PROXY_H)
#define L3_MIXED_PROXY_H

#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "classy/include/semantics/Runtime.h"
#include "mixed/include/ast/Type.h"

namespace l3::mixed {

class Proxy {
public:
  Proxy(l3::classy::ObjectRef object, std::shared_ptr<const Shape> shape)
      : obj(std::move(object)), typ(std::move(shape)) {}

  const l3::classy::ObjectRef& object() const { return obj; }
  const Shape& shape() const { return *typ; }
  const std::shared_ptr<const Shape>& sharedShape() const { return typ; }

  /* Returns nullptr when absent; caller decides whether that is an error. */
  const Type* fieldType(const std::string& field) const;
  const MethodType* methodType(const std::string& method) const;

private:
  l3::classy::ObjectRef obj;
  std::shared_ptr<const Shape> typ;
};

using ProxyRef = std::shared_ptr<const Proxy>;

/* Runtime values: numbers, objects and proxies. */
using Value = std::variant<double, l3::classy::ObjectRef, ProxyRef>;

bool isNumber(const Value& value);
bool isObject(const Value& value);
bool isProxy(const Value& value);

/* Precondition: isObject / isProxy */
const l3::classy::ObjectRef& objectOf(const Value& value);
/* Precondition: isProxy */
const ProxyRef& proxyOf(const Value& value);

/* Extract the underlying object from an object or proxy; a number is a logic error. */
const l3::classy::ObjectRef& unwrap(const Value& value);

/* True iff value (possibly a proxy) is an instance of className; numbers are false. */
bool instanceOf(const Value& value, const std::string& className);

/* Returns a conforming value when value matches type, otherwise nullopt.
 * Unions are rejected for non-proxy values at runtime: branches are Shapes and the
 * runtime cannot choose a branch, so callers must pass proxies for union-typed slots. */
std::optional<Value> conform(const Value& value, const Type& type);

}

#endif
