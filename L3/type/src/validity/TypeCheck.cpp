#include "type/include/validity/TypeCheck.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "type/include/ast/Type.h"

namespace l3::type {
namespace {

using ShapePtr = std::shared_ptr<const Shape>;

/* Class name -> Shape map. */
using SClasses = std::map<std::string, ShapePtr>;

/* Variable name -> Type; later bindings overwrite earlier ones (shadowing). */
using TEnv = std::map<std::string, Type>;

[[noreturn]] void fail(const std::string& message) { throw TypeError(message); }

std::string show(const Type& type);

std::string show(const Shape& shape) {
  std::string text = "((";
  for (std::size_t index = 0; index < shape.fieldTypes().size(); ++index) {
    if (index != 0) {
      text += " ";
    }
    const FieldType& field = shape.fieldTypes()[index];
    text += "(" + field.name + " " + show(field.type) + ")";
  }
  text += ") (";
  for (std::size_t index = 0; index < shape.methodTypes().size(); ++index) {
    if (index != 0) {
      text += " ";
    }
    const MethodType& method = shape.methodTypes()[index];
    text += "(" + method.name + " (";
    for (std::size_t position = 0; position < method.params.size(); ++position) {
      if (position != 0) {
        text += " ";
      }
      text += show(method.params[position]);
    }
    text += ") " + show(method.ret) + ")";
  }
  return text + "))";
}

std::string show(const Type& type) { return type.isReal() ? "REAL" : show(type.shape()); }

/* Validity checks guarantee every variable is declared; report a clear error instead of std::out_of_range. */
const Type& lookup(const TEnv& env, const std::string& name, const std::string& place) {
  const auto found = env.find(name);
  if (found == env.end()) {
    fail(place + ": " + name + " has no type information (validity check should reject undeclared names first)");
  }
  return found->second;
}

const Shape& shapeOf(const Type& type, const std::string& place) {
  if (type.isReal()) {
    fail(place + ": expected an object, got REAL");
  }
  return type.shape();
}

ShapePtr classShape(const SClasses& classes, const std::string& className,
                    const std::string& place) {
  const auto found = classes.find(className);
  if (found == classes.end()) {
    fail(place + ": class not visible: " + className + " (validity check should reject this first)");
  }
  return found->second;
}

void requireReal(const TEnv& env, const std::string& name, const std::string& place) {
  const Type& actual = lookup(env, name, place);
  if (!actual.isReal()) {
    fail(place + " (" + name + ") must be REAL, got " + show(actual));
  }
}

Type checkExpression(const l3::classy::AstNode& expression, const SClasses& classes, const TEnv& env);
void checkStatement(const l3::classy::AstNode& statement, const SClasses& classes, const TEnv& env);
void checkBlock(const l3::classy::AstNode& block, const SClasses& classes, TEnv env);

/* Body: declarations extend env, then statements and tail expression are checked. */
Type checkBody(const std::vector<l3::classy::NodePtr>& declarations,
    const std::vector<l3::classy::NodePtr>& statements, const l3::classy::AstNode& result,
    const SClasses& classes, TEnv env) {
  for (const l3::classy::NodePtr& each : declarations) {  // [declarations]
    const auto& declaration = static_cast<const l3::classy::Declaration&>(*each);
    const Type type = checkExpression(*declaration.expression(), classes, env);
    env[declaration.variable()] = type;  // Declaration: infer the variable type from its initializer.
  }

  for (const l3::classy::NodePtr& each : statements) {  // [statements]
    checkStatement(*each, classes, env);
  }

  return checkExpression(result, classes, env);  // Tail expression's type is the body's type.
}

/* Block: no tail expression; check declarations and statements in a copied env so local types do not escape. */
void checkBlock(const l3::classy::AstNode& block, const SClasses& classes, TEnv env) {
  if (block.kind() == l3::classy::BLOCK_SEQ) {
    const auto& sequence = static_cast<const l3::classy::BlockSeq&>(block);
    for (const l3::classy::NodePtr& each : sequence.declarations()) {
      const auto& declaration = static_cast<const l3::classy::Declaration&>(*each);
      env[declaration.variable()] = checkExpression(*declaration.expression(), classes, env);
    }
    for (const l3::classy::NodePtr& each : sequence.statements()) {
      checkStatement(*each, classes, env);
    }
    return;
  }
  if (block.kind() == l3::classy::SINGLE_BLOCK) {
    const auto& single = static_cast<const l3::classy::SingleBlock&>(block);
    checkStatement(*single.statement(), classes, env);
    return;
  }
  fail("block: non-block node in block position");
}

void checkStatement(const l3::classy::AstNode& statement, const SClasses& classes, const TEnv& env) {
  switch (statement.kind()) {
    case l3::classy::ASSIGN: {  // [assignment]
      const auto& assign = static_cast<const l3::classy::Assign&>(statement);
      const Type& expected = lookup(env, assign.variable(), "assignment");
      const Type actual = checkExpression(*assign.expression(), classes, env);
      if (!equalTypes(actual, expected)) {
        fail("assignment: " + assign.variable() + " has type " + show(expected) + ", right-hand side is " +
            show(actual));
      }
      return;
    }
    case l3::classy::IF: {  // Conditional: condition type is unrestricted.
      const auto& conditional = static_cast<const l3::classy::If&>(statement);
      checkExpression(*conditional.condition(), classes, env);
      checkBlock(*conditional.consequent(), classes, env);
      checkBlock(*conditional.alternative(), classes, env);
      return;
    }
    case l3::classy::WHILE: {  // Loop: condition type is unrestricted.
      const auto& loop = static_cast<const l3::classy::While&>(statement);
      checkExpression(*loop.condition(), classes, env);
      checkBlock(*loop.loopBody(), classes, env);
      return;
    }
    case l3::classy::FIELD_SET: {  // [field mutation]
      const auto& mutation = static_cast<const l3::classy::FieldSet&>(statement);
      const Shape& target = shapeOf(lookup(env, mutation.objectRef(), "field assignment"), "field assignment");
      const FieldType* field = target.field(mutation.fieldName());
      if (field == nullptr) {
        fail("field assignment: " + show(target) + " has no field " + mutation.fieldName());
      }
      const Type actual = checkExpression(*mutation.expression(), classes, env);
      if (!equalTypes(actual, field->type)) {
        fail("field assignment: " + mutation.fieldName() + " has type " + show(field->type) + ", right-hand side is " +
            show(actual));
      }
      return;
    }
    default:
      fail("statement: non-statement node in statement position");
  }
}

Type checkExpression(const l3::classy::AstNode& expression, const SClasses& classes, const TEnv& env) {
  switch (expression.kind()) {
    case l3::classy::NUM:
      return Type();  // [numerical literal]
    case l3::classy::VAR:  // [variable]
      return lookup(env, static_cast<const l3::classy::Var&>(expression).value(), "variable reference");
    case l3::classy::BIN_OP: {
      const auto& operation = static_cast<const l3::classy::BinOp&>(expression);
      if (operation.operation() == l3::classy::BinOpKind::EQ) {
        return Type();  // Equality: operands may have any type.
      }
      requireReal(env, operation.leftOperand(), "binary left operand");  // [+]/[/]
      requireReal(env, operation.rightOperand(), "binary right operand");
      return Type();
    }
    case l3::classy::NEW: {  // [new]
      const auto& creation = static_cast<const l3::classy::New&>(expression);
      const ShapePtr shape = classShape(classes, creation.classOf(), "new");
      if (creation.arguments().size() != shape->fieldTypes().size()) {
        fail("new " + creation.classOf() + ": expects " +
            std::to_string(shape->fieldTypes().size()) + " arguments, got " +
            std::to_string(creation.arguments().size()));
      }
      for (std::size_t index = 0; index < creation.arguments().size(); ++index) {
        const Type actual = lookup(env, creation.arguments()[index], "new argument");
        const Type& expected = shape->fieldTypes()[index].type;
        if (!equalTypes(actual, expected)) {
          fail("new " + creation.classOf() + " argument #" + std::to_string(index + 1) + " (" +
              creation.arguments()[index] + ") must be " + show(expected) + ", got " +
              show(actual));
        }
      }
      return Type(shape);
    }
    case l3::classy::FIELD_GET: {  // [get]
      const auto& reference = static_cast<const l3::classy::FieldGet&>(expression);
      const Shape& target = shapeOf(lookup(env, reference.objectRef(), "field access"), "field access");
      const FieldType* field = target.field(reference.fieldName());
      if (field == nullptr) {
        fail("field access: " + show(target) + " has no field " + reference.fieldName());
      }
      return field->type;
    }
    case l3::classy::METHOD_CALL: {  // [call]
      const auto& call = static_cast<const l3::classy::MethodCall&>(expression);
      const Shape& target = shapeOf(lookup(env, call.objectRef(), "method call"), "method call");
      const MethodType* signature = target.method(call.methodName());
      if (signature == nullptr) {
        fail("method call: " + show(target) + " has no method " + call.methodName());
      }
      if (call.arguments().size() != signature->params.size()) {
        fail("method call " + call.methodName() + ": signature expects " +
            std::to_string(signature->params.size()) + " arguments, got " +
            std::to_string(call.arguments().size()));
      }
      for (std::size_t index = 0; index < call.arguments().size(); ++index) {
        const Type actual = lookup(env, call.arguments()[index], "method call argument");
        if (!equalTypes(actual, signature->params[index])) {
          fail("method call " + call.methodName() + " argument #" + std::to_string(index + 1) +
              " (" + call.arguments()[index] + ") must be " + show(signature->params[index]) +
              ", got " + show(actual));
        }
      }
      return signature->ret;
    }
    case l3::classy::ISA: {  // isa: both sides need only be Shapes; they need not be equal.
      const auto& check = static_cast<const l3::classy::Isa&>(expression);
      shapeOf(lookup(env, check.objectRef(), "isa target"), "isa target");
      classShape(classes, check.classOf(), "isa");
      return Type();
    }
    default:
      fail("expression: non-expression node in expression position");
  }
}

/* Method: bind this and parameters, then the body type must equal the declared return type. */
void checkMethod(const l3::classy::Class& cls, const l3::classy::Method& method,
    const MethodType& signature, const SClasses& classes, const ShapePtr& selfShape) {
  const std::string place = "class " + cls.className() + " method " + method.methodName();

  if (method.parameters().size() != signature.params.size()) {
    fail(place + ": signature expects " + std::to_string(signature.params.size()) + " parameters, method defines " +
        std::to_string(method.parameters().size()));
  }

  TEnv env;
  env["this"] = Type(selfShape);  // Bind implicit `this` to the class Shape before parameters.
  for (std::size_t index = 0; index < method.parameters().size(); ++index) {
    env[method.parameters()[index]] = signature.params[index];
  }

  const Type actual =
      checkBody(method.declarations(), method.statements(), *method.expression(), classes, env);
  if (!equalTypes(actual, signature.ret)) {
    fail(place + ": returns " + show(actual) + ", signature requires " + show(signature.ret));
  }
}

/* Class: fields must match Shape fields in order; methods match Shape by name set. */
void checkClass(const l3::classy::Class& cls, const SClasses& classes) {
  const std::string place = "class " + cls.className();
  const ShapePtr shape = classShape(classes, cls.className(), place);

  const std::vector<FieldType>& declaredFields = shape->fieldTypes();
  const std::vector<std::string>& definedFields = cls.fieldNames();
  if (declaredFields.size() != definedFields.size()) {
    fail(place + ": class has " + std::to_string(definedFields.size()) + " fields, Shape has " +
        std::to_string(declaredFields.size()));
  }
  for (std::size_t index = 0; index < declaredFields.size(); ++index) {
    if (declaredFields[index].name != definedFields[index]) {
      fail(place + ": field " + std::to_string(index + 1) + " is called " +
          definedFields[index] + " in the class and " + declaredFields[index].name +
          " in the Shape (fields must match by name and order)");
    }
  }

  if (shape->methodTypes().size() != cls.methodDefinitions().size()) {
    fail(place + ": class has " + std::to_string(cls.methodDefinitions().size()) +
        " methods, Shape has " + std::to_string(shape->methodTypes().size()));
  }
  for (const l3::classy::NodePtr& each : cls.methodDefinitions()) {
    const auto& method = static_cast<const l3::classy::Method&>(*each);
    const MethodType* signature = shape->method(method.methodName());
    if (signature == nullptr) {
      fail(place + ": Shape has no method " + method.methodName());
    }
    checkMethod(cls, method, *signature, classes, shape);
  }
}

}

void checkTypes(const TypedSystem& system) {
  /* Each module sees only earlier modules; accumulate module -> exported class name and Shape for import lookup. */
  std::map<std::string, std::pair<std::string, ShapePtr>> exported;
  for (const TypedModule& module : system.modules()) {
    SClasses classes;  // [imports]
    for (const l3::module::Import& spec : module.importSpecs()) {  // [an import]
      const auto found = exported.find(spec.moduleName());
      if (found == exported.end()) {
        fail("module " + module.moduleName() + " imports missing module " + spec.moduleName() +
            " (validity check should reject this first)");
      }
      classes[found->second.first] = found->second.second;
    }
    classes[module.classDefinition().className()] = module.shapeOfExportedClass();  // [module]

    checkClass(module.classDefinition(), classes);
    exported[module.moduleName()] = {module.classDefinition().className(),
        module.shapeOfExportedClass()};
  }

  /* Body imports resolve against all modules; the body must have type REAL. */
  SClasses classes;
  for (const l3::module::Import& spec : system.importSpecs()) {
    const auto found = exported.find(spec.moduleName());
    if (found == exported.end()) {
      fail("system body imports missing module " + spec.moduleName() + " (validity check should reject this first)");
    }
    classes[found->second.first] = found->second.second;
  }

  const Type result = checkBody(system.declarations(), system.statements(), *system.expression(),
                                classes, TEnv{});
  if (!result.isReal()) {
    fail("system body must produce REAL, got " + show(result));
  }
}

}
