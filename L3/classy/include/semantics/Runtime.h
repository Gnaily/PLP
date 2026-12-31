/**
 * Runtime representation.
 *
 * Values are numbers or objects. An object is a class name plus a mutable field map;
 * shared_ptr models object aliasing.
 *
 *   Environment  variable name -> location
 *   Store        location -> value
 * Variables live in environments (lexical scope); objects live in the store (dynamic
 * lifetime). Data only: field access, allocation and traversal live elsewhere.
 */
#if !defined(L3_CLASSY_RUNTIME_H)
#define L3_CLASSY_RUNTIME_H

#include <map>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "classy/include/ast/Ast.h"

namespace l3::classy {

class Object;

/* Stored object; shared_ptr makes object aliasing the default. */
using ObjectRef = std::shared_ptr<Object>;
using Value = std::variant<double, ObjectRef>;

class Object {
public:
  Object(std::string className, std::vector<std::string> fieldNames);

  const std::string& classOf() const { return name; }

  bool hasField(const std::string& field) const;
  /* Precondition: hasField(field) */
  Value readField(const std::string& field) const;
  /* Precondition: hasField(field) */
  void writeField(const std::string& field, Value value);

  const std::vector<std::string>& fieldNames() const { return order; }

private:
  std::string name;
  std::vector<std::string> order;
  std::map<std::string, Value> cells;
};

bool isObject(const Value& value);
ObjectRef objectOf(const Value& value);
/* Builds an instance of C; callers must ensure argument count matches field count. */
Value makeInstance(const Class& definition, const std::vector<Value>& fieldValues);

/* ------------------------------------------------------------ Env / Store */

using Loc = long long;

class Store {
public:
  /* Allocates a fresh location and stores value there. */
  Loc allocate(Value value);

  Value read(Loc location) const;
  void write(Loc location, Value value);
  bool holds(Loc location) const;

private:
  std::map<Loc, Value> cells;
};

class Env {
public:
  bool declares(const std::string& variable) const;
  /* Precondition: declares(variable) */
  Loc locate(const std::string& variable) const;
  void bind(const std::string& variable, Loc location);

private:
  std::map<std::string, Loc> table;
};

/* ------------------------------------------------------------- ClassTable */

/* Class definitions are fixed for the whole run: built once at load, read-only after. */
class ClassTable {
public:
  explicit ClassTable(const Program& program);

  bool defines(const std::string& className) const;
  /* Precondition: defines(className) */
  const Class& definitionOf(const std::string& className) const;
  /* Precondition: class defines the named method. */
  const Method& methodOf(const std::string& className, const std::string& method) const;

private:
  std::map<std::string, const Class*> classes;
};

}

#endif
