#include "classy/include/semantics/Runtime.h"

#include <stdexcept>
#include <utility>

namespace l3::classy {

// ------------------------------------------------------------------ Object

Object::Object(std::string className, std::vector<std::string> fieldNames)
    : name(std::move(className)), order(std::move(fieldNames)) {
  for (const auto& field : order) {
    cells.emplace(field, 0.0);
  }
}

bool Object::hasField(const std::string& field) const { return cells.find(field) != cells.end(); }

Value Object::readField(const std::string& field) const {
  const auto cell = cells.find(field);
  if (cell == cells.end()) {
    throw std::logic_error("object " + name + " has no field " + field);
  }
  return cell->second;
}

void Object::writeField(const std::string& field, Value value) {
  const auto cell = cells.find(field);
  if (cell == cells.end()) {
    throw std::logic_error("object " + name + " has no field " + field);
  }
  cell->second = std::move(value);
}

bool isObject(const Value& value) { return std::holds_alternative<ObjectRef>(value); }

ObjectRef objectOf(const Value& value) {
  if (!isObject(value)) {
    throw std::logic_error("value is not an object");
  }
  return std::get<ObjectRef>(value);
}

Value makeInstance(const Class& definition, const std::vector<Value>& fieldValues) {
  if (definition.fieldNames().size() != fieldValues.size()) {
    throw std::logic_error("new " + definition.className() + " argument count does not match field count");
  }
  auto instance = std::make_shared<Object>(definition.className(), definition.fieldNames());
  for (size_t i = 0; i < fieldValues.size(); ++i) {
    instance->writeField(definition.fieldNames()[i], fieldValues[i]);
  }
  return Value{instance};
}

// ------------------------------------------------------------- Store / Env

Loc Store::allocate(Value value) {
  // Locations are never reused, so cells.size() is the next fresh location.
  const Loc fresh = static_cast<Loc>(cells.size());
  cells.emplace(fresh, std::move(value));
  return fresh;
}

Value Store::read(Loc location) const {
  const auto cell = cells.find(location);
  if (cell == cells.end()) {
    throw std::logic_error("location " + std::to_string(location) + " has no value");
  }
  return cell->second;
}

void Store::write(Loc location, Value value) {
  const auto cell = cells.find(location);
  if (cell == cells.end()) {
    throw std::logic_error("location " + std::to_string(location) + " has no value");
  }
  cell->second = std::move(value);
}

bool Store::holds(Loc location) const { return cells.find(location) != cells.end(); }

bool Env::declares(const std::string& variable) const {
  return table.find(variable) != table.end();
}

Loc Env::locate(const std::string& variable) const {
  const auto binding = table.find(variable);
  if (binding == table.end()) {
    throw std::logic_error("variable " + variable + " is not bound to a location");
  }
  return binding->second;
}

void Env::bind(const std::string& variable, Loc location) { table[variable] = location; }

// -------------------------------------------------------------- ClassTable

ClassTable::ClassTable(const Program& program) {
  for (const auto& each : program.classDefinitions()) {
    const auto& definition = static_cast<const Class&>(*each);
    classes.emplace(definition.className(), &definition);
  }
}

bool ClassTable::defines(const std::string& className) const {
  return classes.find(className) != classes.end();
}

const Class& ClassTable::definitionOf(const std::string& className) const {
  const auto found = classes.find(className);
  if (found == classes.end()) {
    throw std::logic_error("class " + className + " is not defined");
  }
  return *found->second;
}

const Method& ClassTable::methodOf(const std::string& className, const std::string& method) const {
  const Class& definition = definitionOf(className);
  for (const auto& each : definition.methodDefinitions()) {
    const auto& candidate = static_cast<const Method&>(*each);
    if (candidate.methodName() == method) {
      return candidate;
    }
  }
  throw std::logic_error("class " + className + " has no method " + method);
}

}
