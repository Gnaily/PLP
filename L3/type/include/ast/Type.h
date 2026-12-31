/**
 * Type / Shape data model.
 *
 *   Type       ::= REAL | Shape
 *   Shape      ::= ((FieldType* ) (MethodType* ))
 *   FieldType  ::= (FieldName Type)
 *   MethodType ::= (MethodName (Type* ) Type)
 *
 * REAL uses a null shape pointer; Type shares an immutable Shape via shared_ptr.
 * Equality lives in equalTypes / equalShapes: fields compare in order, methods compare
 * as an unordered set of names with matching signatures. Data only.
 */
#if !defined(L3_TYPE_TYPE_H)
#define L3_TYPE_TYPE_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace l3::type {

class Shape;

class Type {
public:
  /* REAL */
  Type() = default;

  /* Precondition: shape is non-null (object types come from a module Shape). */
  explicit Type(std::shared_ptr<const Shape> shape) : shapeType(std::move(shape)) {}

  bool isReal() const { return !shapeType; }

  /* Precondition: !isReal() */
  const Shape& shape() const;

  /* Precondition: !isReal() */
  const std::shared_ptr<const Shape>& sharedShape() const { return shapeType; }

private:
  std::shared_ptr<const Shape> shapeType;
};

struct FieldType {
  std::string name;
  Type type;
};

struct MethodType {
  std::string name;
  std::vector<Type> params;
  Type ret;
};

class Shape {
public:
  Shape(std::vector<FieldType> fields, std::vector<MethodType> methods)
      : fields(std::move(fields)), methods(std::move(methods)) {}

  const std::vector<FieldType>& fieldTypes() const { return fields; }
  const std::vector<MethodType>& methodTypes() const { return methods; }

  /* Returns nullptr when not found; callers decide whether that is an error. */
  const FieldType* field(const std::string& name) const;
  const MethodType* method(const std::string& name) const;

private:
  std::vector<FieldType> fields;
  std::vector<MethodType> methods;
};

bool equalTypes(const Type& left, const Type& right);

/* Fields compare in order; methods compare by name set regardless of order. */
bool equalShapes(const Shape& left, const Shape& right);

}

#endif
