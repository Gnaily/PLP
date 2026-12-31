#include "mixed/include/validity/TypeCheck.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace l3::mixed {
namespace {

using ShapePtr = std::shared_ptr<const Shape>;

/* Class name -> Shape map. */
using SClasses = std::map<std::string, ShapePtr>;

/* Variable name -> Type; later bindings overwrite earlier ones (shadowing). */
using TEnv = std::map<std::string, Type>;

[[noreturn]] void fail(const std::string& message) { throw TypeError(message); }

std::string show(const Type& type);
std::string show(const Shape& shape);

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

std::string show(const Type& type) {
  if (type.isReal()) {
    return "REAL";
  }
  if (type.isUnion()) {
    return "(U " + show(type.leftBranch()) + " " + show(type.rightBranch()) + ")";
  }
  return show(type.shape());
}

/* Validity checks guarantee every variable is declared; report a clear error if not found. */
const Type& lookup(const TEnv& env, const std::string& name, const std::string& place) {
  const auto found = env.find(name);
  if (found == env.end()) {
    fail(place + ": " + name + " has no type information (validity check should reject undeclared names first)");
  }
  return found->second;
}

/* Field get/call receivers must be a single Shape, not a union. */
const Shape& shapeOf(const Type& type, const std::string& place) {
  if (type.isReal()) {
    fail(place + ": expected an object, got REAL");
  }
  if (type.isUnion()) {
    fail(place + ": expected a Shape, got union type " + show(type) +
        " (narrow it with (if0 (o isa C) ...) first)");
  }
  return type.shape();
}

ShapePtr classShape(const SClasses& classes, const std::string& className, const std::string& place) {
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
void checkStatement(const l3::classy::AstNode& statement, const SClasses& classes, TEnv env);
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

/* isa test: split o's type by C's Shape into two branches; otherwise both branches use
 * the original env. Returns true when this is an isa test. */
bool checkBranches(const std::string& place, const l3::classy::AstNode& test, const l3::classy::AstNode& first,
    const l3::classy::AstNode& second, const SClasses& classes, TEnv env) {
  checkExpression(test, classes, env);
  if (test.kind() != l3::classy::ISA) {
    return false;
  }

  const auto& check = static_cast<const l3::classy::Isa&>(test);
  const ShapePtr base = classShape(classes, check.classOf(), place);
  const auto found = env.find(check.objectRef());
  /* The tested object is in the type env (isa just looked it up). */
  if (found == env.end()) {
    fail(place + ": isa target " + check.objectRef() + " has no type information");
  }

  const Split pieces = splitType(found->second, *base);
  TEnv matched = env;
  matched[check.objectRef()] = pieces.matched;
  checkBlock(first, classes, matched);

  TEnv rest = env;
  rest[check.objectRef()] = pieces.rest;
  checkBlock(second, classes, rest);
  return true;
}

void checkStatement(const l3::classy::AstNode& statement, const SClasses& classes, TEnv env) {
  switch (statement.kind()) {
    case l3::classy::ASSIGN: {  // Assignment: variable type subsumes right-hand type.
      const auto& assign = static_cast<const l3::classy::Assign&>(statement);
      const Type& expected = lookup(env, assign.variable(), "assignment");
      const Type actual = checkExpression(*assign.expression(), classes, env);
      if (!subsumes(expected, actual)) {
        fail("assignment: " + assign.variable() + " has type " + show(expected) +
            ", right-hand side is " + show(actual) + " (right-hand type must be subsumed by the variable type)");
      }
      return;
    }
    case l3::classy::IF: {  // [conditional (isa)] / [conditional (other)]
      const auto& conditional = static_cast<const l3::classy::If&>(statement);
      if (checkBranches("conditional", *conditional.condition(), *conditional.consequent(),
                        *conditional.alternative(), classes, std::move(env))) {
        return;
      }
      checkBlock(*conditional.consequent(), classes, env);
      checkBlock(*conditional.alternative(), classes, env);
      return;
    }
    case l3::classy::WHILE: {  // [loop (isa)] / [loop (other)]
      const auto& loop = static_cast<const l3::classy::While&>(statement);
      if (checkBranches("loop", *loop.condition(), *loop.loopBody(), *loop.loopBody(), classes,
                        std::move(env))) {
        return;
      }
      checkBlock(*loop.loopBody(), classes, env);
      return;
    }
    case l3::classy::FIELD_SET: {  // Field mutation: same rule as assignment.
      const auto& mutation = static_cast<const l3::classy::FieldSet&>(statement);
      const Shape& target = shapeOf(lookup(env, mutation.objectRef(), "field assignment"), "field assignment");
      const FieldType* field = target.field(mutation.fieldName());
      if (field == nullptr) {
        fail("field assignment: " + show(target) + " has no field " + mutation.fieldName());
      }
      const Type actual = checkExpression(*mutation.expression(), classes, env);
      if (!subsumes(field->type, actual)) {
        fail("field assignment: " + mutation.fieldName() + " has type " + show(field->type) +
            ", right-hand side is " + show(actual));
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
    case l3::classy::NEW: {  // New: field types must equal Shape field types in order.
      const auto& creation = static_cast<const l3::classy::New&>(expression);
      const ShapePtr shape = classShape(classes, creation.classOf(), "new");
      if (creation.arguments().size() != shape->fieldTypes().size()) {
        fail("new " + creation.classOf() + ": expects " + std::to_string(shape->fieldTypes().size()) +
            " arguments, got " + std::to_string(creation.arguments().size()));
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
    case l3::classy::FIELD_GET: {  // Field get: receiver must be a single Shape (narrow unions first).
      const auto& reference = static_cast<const l3::classy::FieldGet&>(expression);
      const Shape& target = shapeOf(lookup(env, reference.objectRef(), "field access"), "field access");
      const FieldType* field = target.field(reference.fieldName());
      if (field == nullptr) {
        fail("field access: " + show(target) + " has no field " + reference.fieldName());
      }
      return field->type;
    }
    case l3::classy::METHOD_CALL: {  // Call: argument types must be subsumed by parameter types.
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
        if (!subsumes(signature->params[index], actual)) {
          fail("method call " + call.methodName() + " argument #" + std::to_string(index + 1) + " (" +
              call.arguments()[index] + ") must be " + show(signature->params[index]) +
              ", got " + show(actual) + " (argument type must be subsumed by parameter type)");
        }
      }
      return signature->ret;
    }
    case l3::classy::ISA: {  // isa: object may be a Shape or union; class must be visible.
      const auto& check = static_cast<const l3::classy::Isa&>(expression);
      const Type& target = lookup(env, check.objectRef(), "isa target");
      if (target.isReal()) {
        fail("isa target: expected an object, got REAL");
      }
      classShape(classes, check.classOf(), "isa");
      return Type();
    }
    default:
      fail("expression: non-expression node in expression position");
  }
}

/* Method: bind this and parameters; body type must be subsumed by declared return type. */
void checkMethod(const l3::classy::Class& cls, const l3::classy::Method& method, const MethodType& signature,
    const SClasses& classes, const ShapePtr& selfShape) {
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
  if (!subsumes(signature.ret, actual)) {
    fail(place + ": returns " + show(actual) + ", signature requires " + show(signature.ret) +
        " (return type must be subsumed by the signature)");
  }
}

/* Class: fields match Shape fields in order; methods match by name set. */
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
      fail(place + ": field " + std::to_string(index + 1) + " is called " + definedFields[index] +
          " in the class and " + declaredFields[index].name +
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

Split splitType(const Type& type, const Shape& base) {
  if (type.isUnion()) {
    if (type.leftBranch().isShape() && equalShapes(type.leftBranch().shape(), base)) {
      return Split{type.leftBranch(), type.rightBranch()};
    }
    if (type.rightBranch().isShape() && equalShapes(type.rightBranch().shape(), base)) {
      return Split{type.rightBranch(), type.leftBranch()};
    }
  }
  /* If type cannot be split, both branches fall back to the original type and normal checking applies. */
  return Split{type, type};
}

void checkTypes(const MixedSystem& system) {
  /* Each module sees only earlier modules; accumulate module -> exported class name and optional Shape. */
  std::map<std::string, std::string> classNameOf;
  std::map<std::string, ShapePtr> typedShapes;

  for (const MixedModule& module : system.modules()) {
    classNameOf[module.moduleName()] = module.classDefinition().className();  // [module]

    /* Untyped modules are not checked; only record their module name. */
    if (!module.isTyped()) {
      continue;
    }

    SClasses classes;  // [imports]
    for (const MixedImport& spec : module.importSpecs()) {  // [an import]
      const auto found = classNameOf.find(spec.moduleName());
      if (found == classNameOf.end()) {
        fail("module " + module.moduleName() + " imports missing module " + spec.moduleName() +
            " (validity check should reject this first)");
      }
      /* timport Shape is the type checker's only knowledge of that external code; typed modules use their own declared Shape. */
      classes[found->second] = spec.hasShape() ? spec.shape() : typedShapes.at(spec.moduleName());
    }

    typedShapes[module.moduleName()] = module.shapeOfExportedClass();
    classes[module.classDefinition().className()] = module.shapeOfExportedClass();
    checkClass(module.classDefinition(), classes);
  }

  /* Body imports resolve against all modules; the body must have type REAL. */
  SClasses classes;
  for (const MixedImport& spec : system.importSpecs()) {
    const auto found = classNameOf.find(spec.moduleName());
    if (found == classNameOf.end()) {
      fail("system body imports missing module " + spec.moduleName() + " (validity check should reject this first)");
    }
    classes[found->second] = spec.hasShape() ? spec.shape() : typedShapes.at(spec.moduleName());
  }

  const Type result = checkBody(system.declarations(), system.statements(), *system.expression(),
                                classes, TEnv{});
  if (!result.isReal()) {
    fail("system body must produce REAL, got " + show(result));
  }
}

}
