/**
 * Type / Shape data model with union types.
 *
 *    Type       ::= REAL | Shape | (U Shape Shape)
 *    Shape      ::= ((FieldType* ) (MethodType* ))
 *    FieldType  ::= (FieldName Type)
 *    MethodType ::= (MethodName (Type* ) Type)
 *
 * Field, parameter and return types may themselves be unions, so this Shape differs
 * from the non-union version.
 *
 * Union branches are stored as Type; the parser rejects REAL branches and validity
 * checks each branch is a valid Shape. Unions are binary (U A B).
 * Equality and subsumption live in equalTypes / equalShapes / subsumes; branch order
 * does not affect equality or subsumption. Data only.
 */
#if !defined(L3_MIXED_TYPE_H)
#define L3_MIXED_TYPE_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace l3::mixed {

class Shape;

class Type {
public:
  /* REAL */
  Type() = default;

  /* Precondition: shape is non-null (object types come from a Shape). */
  explicit Type(std::shared_ptr<const Shape> shape) : tag(Kind::shape), shapeType(std::move(shape)) {}

  /* Precondition: both branches have Shape type. (U A B) is order-insensitive for equality and subsumption. */
  Type(const Type& left, const Type& right)
      : tag(Kind::unionType),
        leftBranchType(std::make_shared<const Type>(left)),
        rightBranchType(std::make_shared<const Type>(right)) {}

  bool isReal() const { return tag == Kind::real; }
  bool isShape() const { return tag == Kind::shape; }
  bool isUnion() const { return tag == Kind::unionType; }

  /* Precondition: isShape() */
  const Shape& shape() const;
  const std::shared_ptr<const Shape>& sharedShape() const { return shapeType; }

  /* Precondition: isUnion() */
  const Type& leftBranch() const { return *leftBranchType; }
  const Type& rightBranch() const { return *rightBranchType; }

private:
  enum class Kind { real, shape, unionType };

  Kind tag = Kind::real;
  std::shared_ptr<const Shape> shapeType;
  std::shared_ptr<const Type> leftBranchType;
  std::shared_ptr<const Type> rightBranchType;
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

/* Union types are equal iff their branches are pairwise equal, regardless of order. */
bool equalTypes(const Type& left, const Type& right);

/* Fields compare in order; methods compare by name set regardless of order. */
bool equalShapes(const Shape& left, const Shape& right);

/* T1 subsumes T2 iff they are equal, or T1 is a union and T2 equals one of its branches. Asymmetric: Shape A does not subsume (U A B). */
bool subsumes(const Type& general, const Type& specific);

}

#endif
