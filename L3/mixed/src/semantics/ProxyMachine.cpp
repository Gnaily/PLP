#include "mixed/include/semantics/ProxyMachine.h"

#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "classy/include/semantics/Instructions.h"
#include "classy/include/semantics/Numbers.h"

namespace l3::mixed {
namespace {

using l3::classy::asExpression;
using l3::classy::blockInstructions;
using l3::classy::methodInstructions;

Value lookupVariable(const std::string& variable, const l3::classy::Env& env, const Store& store) {
  if (!env.declares(variable)) {
    throw std::logic_error("variable " + variable + " is not in the environment");
  }
  return store.read(env.locate(variable));
}

State failed(const State& state, std::string message) {
  State next = state;
  next.control = Failure{std::move(message)};
  return next;
}

/* Two value representations: Classy's Value (number/object) and Mixed's Value (adds proxy). Object fields use Classy records, so convert at boundaries. */
l3::classy::Value toClassyRecord(const Value& value) {
  if (const auto* number = std::get_if<double>(&value)) {
    return l3::classy::Value{*number};
  }
  return l3::classy::Value{l3::classy::ObjectRef(unwrap(value))};
}

Value fromClassyRecord(const l3::classy::Value& value) {
  if (const auto* number = std::get_if<double>(&value)) {
    return Value{*number};
  }
  return Value{l3::classy::objectOf(value)};
}

std::string describe(const Value& value) {
  if (isNumber(value)) {
    return "number";
  }
  if (isProxy(value)) {
    return "proxy";
  }
  return "object";
}

/* Structural equality unwraps proxies first: numbers compare basically equal; otherwise compare object identity. */
Value structurallyEqual(const Value& left, const Value& right) {
  const auto* m = std::get_if<double>(&left);
  const auto* n = std::get_if<double>(&right);
  if (m != nullptr && n != nullptr) {
    return Value{l3::classy::compareSame(*m, *n)};
  }
  if (m != nullptr || n != nullptr) {
    return Value{1.0};
  }
  return Value{unwrap(left).get() == unwrap(right).get() ? 0.0 : 1.0};
}

/* New: typed class arguments conform first, then wrap the instance in a proxy. */
std::variant<Value, Failure> evaluateNew(const l3::classy::New& creation, const l3::classy::Env& env,
    const Store& store, const ClassTable& classes) {
  if (!classes.defines(creation.classOf())) {
    return Failure{"class " + creation.classOf() + " is not defined"};
  }
  const l3::classy::Class& definition = classes.definitionOf(creation.classOf());
  if (creation.arguments().size() != definition.fieldNames().size()) {
    return Failure{"(new " + creation.classOf() + " (" +
        std::to_string(creation.arguments().size()) + " arguments)) but the class declares " +
        std::to_string(definition.fieldNames().size()) + " fields"};
  }

  std::vector<Value> fieldValues;
  fieldValues.reserve(creation.arguments().size());
  for (const auto& each : creation.arguments()) {
    fieldValues.push_back(lookupVariable(each, env, store));
  }

  std::vector<l3::classy::Value> records;
  records.reserve(fieldValues.size());
  for (const Value& each : fieldValues) {
    records.push_back(toClassyRecord(each));
  }

  const std::shared_ptr<const Shape> typ = classes.typeOfClass(creation.classOf());
  const l3::classy::ObjectRef object = l3::classy::objectOf(l3::classy::makeInstance(definition, records));
  if (typ == nullptr) {
    return Value{object};
  }

  for (size_t i = 0; i < fieldValues.size(); ++i) {
    const FieldType* declared = typ->field(definition.fieldNames()[i]);
    if (declared == nullptr) {
      return Failure{"class " + creation.classOf() + " type has no field " +
          definition.fieldNames()[i]};
    }
    if (!conform(fieldValues[i], declared->type)) {
      return Failure{"(new " + creation.classOf() + ") argument " + definition.fieldNames()[i] +
          " is " + describe(fieldValues[i]) + ", which does not match the declared field type"};
    }
  }

  return Value{std::make_shared<const Proxy>(object, typ)};
}

/* Field get: if target is a proxy, the result must conform to the declared field type. */
std::variant<Value, Failure> evaluateFieldGet(const l3::classy::FieldGet& access, const l3::classy::Env& env,
    const Store& store) {
  const Value target = lookupVariable(access.objectRef(), env, store);
  if (isNumber(target)) {
    return Failure{"(" + access.objectRef() + " --> " + access.fieldName() + ") target is not an object"};
  }

  if (isProxy(target)) {
    const Proxy& proxy = *proxyOf(target);
    const Type* declared = proxy.fieldType(access.fieldName());
    if (declared == nullptr) {
      return Failure{"proxy type has no field " + access.fieldName()};
    }
    const l3::classy::Object& object = *proxy.object();
    if (!object.hasField(access.fieldName())) {
      return Failure{"class " + object.classOf() + " has no field " + access.fieldName()};
    }
    const std::optional<Value> conformed =
        conform(fromClassyRecord(object.readField(access.fieldName())), *declared);
    if (!conformed) {
      return Failure{"field " + access.fieldName() + " value does not match its declared type"};
    }
    return *conformed;
  }

  const l3::classy::Object& object = *objectOf(target);
  if (!object.hasField(access.fieldName())) {
    return Failure{"class " + object.classOf() + " has no field " + access.fieldName()};
  }
  return fromClassyRecord(object.readField(access.fieldName()));
}

/* Atomic evaluation: new, field access and isa are single steps; method calls are handled separately. */
std::variant<Value, Failure> evaluateAtom(const l3::classy::Expr& expr, const l3::classy::Env& env,
    const Store& store, const ClassTable& classes) {
  switch (expr.kind()) {
    case l3::classy::NUM:
      return Value{static_cast<const l3::classy::Num&>(expr).value()};

    case l3::classy::VAR:
      return Value{lookupVariable(static_cast<const l3::classy::Var&>(expr).value(), env, store)};

    case l3::classy::BIN_OP: {
      const auto& binOp = static_cast<const l3::classy::BinOp&>(expr);
      const Value left = lookupVariable(binOp.leftOperand(), env, store);
      const Value right = lookupVariable(binOp.rightOperand(), env, store);

      if (binOp.operation() == l3::classy::BinOpKind::EQ) {
        return structurallyEqual(left, right);
      }

      const auto* m = std::get_if<double>(&left);
      const auto* n = std::get_if<double>(&right);
      if (m == nullptr || n == nullptr) {
        return Failure{"(" + binOp.leftOperand() + " " +
            (binOp.operation() == l3::classy::BinOpKind::ADD ? "+" : "/") + " " +
            binOp.rightOperand() + ") operand is not a number"};
      }
      if (binOp.operation() == l3::classy::BinOpKind::ADD) {
        return Value{*m + *n};
      }
      if (l3::classy::areBasicallyEqual(*n, 0.0)) {
        return Failure{"(" + binOp.leftOperand() + " / " + binOp.rightOperand() +
            ") divisor is basically 0.0"};
      }
      return Value{*m / *n};
    }

    case l3::classy::NEW:
      return evaluateNew(static_cast<const l3::classy::New&>(expr), env, store, classes);

    case l3::classy::FIELD_GET:
      return evaluateFieldGet(static_cast<const l3::classy::FieldGet&>(expr), env, store);

    case l3::classy::ISA: {
      const auto& check = static_cast<const l3::classy::Isa&>(expr);
      const Value target = lookupVariable(check.objectRef(), env, store);
      /* isa unwraps proxies first so two copies of an untyped class compare correctly. 0.0 means true, 1.0 false. */
      return Value{instanceOf(target, check.classOf()) ? 0.0 : 1.0};
    }

    default:
      throw std::logic_error("evaluateAtom received a method call");
  }
}

State enterBlock(State state, const l3::classy::AstNode& block) {
  l3::classy::Env child = state.kont.topClosure().environment();
  state.kont.push(Frame(blockInstructions(block), nullptr, std::move(child)));
  state.control = Search{};
  return state;
}

/* Method call on a proxy: arguments conform to parameter types and the return type is pushed onto K. */
State enterMethodCall(const State& state, const l3::classy::MethodCall& call, const ClassTable& classes,
                      bool tail) {
  const l3::classy::Env& callerEnv = state.kont.topClosure().environment();
  const Value target = lookupVariable(call.objectRef(), callerEnv, state.store);
  if (isNumber(target)) {
    return failed(state, "(" + call.objectRef() + " --> " + call.methodName() + ") target is not an object");
  }

  const ProxyRef proxy = isProxy(target) ? proxyOf(target) : nullptr;
  const l3::classy::ObjectRef& object = proxy != nullptr ? proxy->object() : objectOf(target);

  if (!classes.defines(object->classOf())) {
    return failed(state, "class " + object->classOf() + " is not defined");
  }
  const l3::classy::Class& definition = classes.definitionOf(object->classOf());
  const l3::classy::Method* method = nullptr;
  for (const auto& each : definition.methodDefinitions()) {
    const auto& candidate = static_cast<const l3::classy::Method&>(*each);
    if (candidate.methodName() == call.methodName()) {
      method = &candidate;
    }
  }
  if (method == nullptr) {
    return failed(state, "class " + object->classOf() + " has no method " + call.methodName());
  }
  if (method->parameters().size() != call.arguments().size()) {
    return failed(state, "method " + call.methodName() + " expects " +
        std::to_string(method->parameters().size()) + " arguments, got " +
        std::to_string(call.arguments().size()));
  }

  /* Evaluate arguments in the caller environment before switching environments. */
  std::vector<Value> argumentValues;
  argumentValues.reserve(call.arguments().size());
  for (const auto& each : call.arguments()) {
    argumentValues.push_back(lookupVariable(each, callerEnv, state.store));
  }

  std::optional<Type> rangeType;
  if (proxy != nullptr) {
    const MethodType* declared = proxy->methodType(call.methodName());
    if (declared == nullptr) {
      return failed(state, "proxy type has no method " + call.methodName());
    }
    if (declared->params.size() != argumentValues.size()) {
      return failed(state, "proxy type method " + call.methodName() + " domain declares " +
          std::to_string(declared->params.size()) + " parameter types, call passed " +
          std::to_string(argumentValues.size()) + " arguments");
    }
    for (size_t i = 0; i < argumentValues.size(); ++i) {
      const std::optional<Value> conformed = conform(argumentValues[i], declared->params[i]);
      if (!conformed) {
        return failed(state, "method " + call.methodName() + " argument #" + std::to_string(i + 1) +
            " argument: " + describe(argumentValues[i]) +
            ", which does not match its declared domain");
      }
      argumentValues[i] = *conformed;
    }
    rangeType = declared->ret;
  }

  State next = state;
  l3::classy::Env calleeEnv;
  /* `this` is bound to the object, not the proxy: method bodies are typed code. */
  calleeEnv.bind("this", next.store.allocate(Value{l3::classy::ObjectRef(object)}));
  for (size_t i = 0; i < method->parameters().size(); ++i) {
    calleeEnv.bind(method->parameters()[i], next.store.allocate(argumentValues[i]));
  }

  Frame frame(methodInstructions(*method), method->expression().get(), std::move(calleeEnv));
  if (tail) {
    next.kont.replaceTop(std::move(frame));
  } else {
    next.kont.push(std::move(frame));
  }
  if (rangeType) {
    next.kont.insertUnderTop(TypeFrame(*rangeType));
  }
  next.control = Search{};
  return next;
}

State searchNext(const State& state, const ClassTable& classes) {
  if (state.kont.topIsType()) {
    throw std::logic_error("searchNext: top of K is a type frame");
  }

  const Frame& frame = state.kont.topClosure();

  if (!frame.hasStatement()) {
    if (!frame.returning()) {
      State next = state;  // Block finished: pop its closure and resume the caller's `:`.
      next.kont.pop();
      return next;
    }
    const l3::classy::Expr& expr = asExpression(&frame.returnExpression(), "return expression");
    if (expr.kind() == l3::classy::METHOD_CALL) {
      return enterMethodCall(state, static_cast<const l3::classy::MethodCall&>(expr), classes, true);
    }
    State next = state;
    next.control = &expr;
    return next;
  }

  const l3::classy::AstNode& stmt = frame.nextStatement();
  const l3::classy::Expr* pending = nullptr;
  switch (stmt.kind()) {
    case l3::classy::ASSIGN:
      pending = &asExpression(static_cast<const l3::classy::Assign&>(stmt).expression().get(),
                              "assignment right-hand side");
      break;
    case l3::classy::DECLARATION:
      pending = &asExpression(static_cast<const l3::classy::Declaration&>(stmt).expression().get(),
                              "def right-hand side");
      break;
    case l3::classy::IF:
      pending = &asExpression(static_cast<const l3::classy::If&>(stmt).condition().get(),
                              "if0 condition");
      break;
    case l3::classy::WHILE:
      pending = &asExpression(static_cast<const l3::classy::While&>(stmt).condition().get(),
                              "while0 condition");
      break;
    case l3::classy::FIELD_SET:
      pending = &asExpression(static_cast<const l3::classy::FieldSet&>(stmt).expression().get(),
                              "field assignment right-hand side");
      break;
    default:
      throw std::logic_error("statement: unrecognized instruction");
  }
  State next = state;
  next.control = pending;
  return next;
}

/* Field set: if target is a proxy, conform the new value first. */
State applyFieldSet(const State& state, const l3::classy::FieldSet& mutation, const Value& value) {
  State next = state;
  const Value target = lookupVariable(mutation.objectRef(), next.kont.topClosure().environment(),
                                      next.store);
  if (isNumber(target)) {
    return failed(state, "field assignment target is not an object");
  }

  if (isProxy(target)) {
    const Proxy& proxy = *proxyOf(target);
    const Type* declared = proxy.fieldType(mutation.fieldName());
    if (declared == nullptr) {
      return failed(state, "proxy type has no field " + mutation.fieldName());
    }
    l3::classy::Object& object = *proxy.object();
    if (!object.hasField(mutation.fieldName())) {
      return failed(state, "class " + object.classOf() + " has no field " + mutation.fieldName());
    }
    const std::optional<Value> conformed = conform(value, *declared);
    if (!conformed) {
      return failed(state, "value written to field " + mutation.fieldName() + " is " + describe(value) +
          ", which does not match its declared type");
    }
    object.writeField(mutation.fieldName(), toClassyRecord(*conformed));
    next.kont.topClosure().advance();
    next.control = Search{};
    return next;
  }

  l3::classy::Object& object = *objectOf(target);
  if (!object.hasField(mutation.fieldName())) {
    return failed(state, "class " + object.classOf() + " has no field " + mutation.fieldName());
  }
  object.writeField(mutation.fieldName(), toClassyRecord(value));
  next.kont.topClosure().advance();
  next.control = Search{};
  return next;
}

/* Value arrives at top frame: check any return type frame, then consume as a statement value or pop. */
State deliverValue(const State& state) {
  const Value value = std::get<Value>(state.control);

  if (state.kont.topIsType()) {
    const Type& range = state.kont.topType().type();
    const std::optional<Value> conformed = conform(value, range);
    State next = state;
    next.kont.pop();
    if (!conformed) {
      next.control = Failure{"method returned " + describe(value) + ", which does not match its declared return type"};
      return next;
    }
    next.control = *conformed;
    return next;
  }

  const Frame& frame = state.kont.topClosure();
  if (!frame.hasStatement()) {
    /* Value is this closure's return value: pop the frame and leave the value in C for the caller. */
    State next = state;
    next.kont.pop();
    return next;
  }

  const l3::classy::AstNode& stmt = frame.nextStatement();

  switch (stmt.kind()) {
    case l3::classy::ASSIGN: {
      const auto& assign = static_cast<const l3::classy::Assign&>(stmt);
      State next = state;
      next.store.write(next.kont.topClosure().environment().locate(assign.variable()), value);
      next.kont.topClosure().advance();
      next.control = Search{};
      return next;
    }
    case l3::classy::DECLARATION: {
      const auto& declaration = static_cast<const l3::classy::Declaration&>(stmt);
      State next = state;
      const Loc fresh = next.store.allocate(value);
      next.kont.topClosure().environment().bind(declaration.variable(), fresh);
      next.kont.topClosure().advance();
      next.control = Search{};
      return next;
    }
    case l3::classy::FIELD_SET:
      return applyFieldSet(state, static_cast<const l3::classy::FieldSet&>(stmt), value);
    case l3::classy::IF: {
      const auto& branch = static_cast<const l3::classy::If&>(stmt);
      const auto* n = std::get_if<double>(&value);
      const bool conditionHolds = n != nullptr && l3::classy::areBasicallyEqual(*n, 0.0);
      const l3::classy::AstNode& chosen = conditionHolds ? *branch.consequent() : *branch.alternative();
      State next = state;
      next.kont.topClosure().advance();
      return enterBlock(std::move(next), chosen);
    }
    case l3::classy::WHILE: {
      const auto& loop = static_cast<const l3::classy::While&>(stmt);
      const auto* n = std::get_if<double>(&value);
      State next = state;
      if (n == nullptr || !l3::classy::areBasicallyEqual(*n, 0.0)) {
        next.kont.topClosure().advance();  // Condition no longer holds: discard the loop.
        next.control = Search{};
        return next;
      }
      return enterBlock(std::move(next), *loop.loopBody());
    }
    default:
      throw std::logic_error("statement: unrecognized instruction");
  }
}

}

// ------------------------------------------------------------------- Store

Loc Store::allocate(Value value) {
  Loc fresh = cells.empty() ? 0 : cells.rbegin()->first + 1;
  cells.emplace(fresh, std::move(value));
  return fresh;
}

Value Store::read(Loc location) const {
  const auto found = cells.find(location);
  if (found == cells.end()) {
    throw std::logic_error("store has no location " + std::to_string(location));
  }
  return found->second;
}

void Store::write(Loc location, Value value) {
  const auto found = cells.find(location);
  if (found == cells.end()) {
    throw std::logic_error("store has no location " + std::to_string(location));
  }
  found->second = std::move(value);
}

bool Store::holds(Loc location) const { return cells.count(location) != 0; }

// ------------------------------------------------------------------- Frame

Frame::Frame(std::vector<const l3::classy::AstNode*> statements, const l3::classy::AstNode* expression,
    l3::classy::Env env)
    : stmts(std::move(statements)), expr(expression), env(std::move(env)) {}

const l3::classy::AstNode& Frame::nextStatement() const {
  if (!hasStatement()) {
    throw std::logic_error("closure has no remaining statements");
  }
  return *stmts[cursor];
}

const l3::classy::AstNode& Frame::returnExpression() const {
  if (!returning()) {
    throw std::logic_error("closure has no tail expression");
  }
  return *expr;
}

// -------------------------------------------------------------------- Kont

Kont Kont::of(const l3::classy::Program& program) {
  std::vector<const l3::classy::AstNode*> instructions;
  instructions.reserve(program.declarations().size() + program.statements().size());
  for (const auto& each : program.declarations()) {
    instructions.push_back(each.get());
  }
  for (const auto& each : program.statements()) {
    instructions.push_back(each.get());
  }
  Kont kont;
  kont.push(Frame(std::move(instructions), program.expression().get(), l3::classy::Env{}));
  return kont;
}

bool Kont::topIsType() const {
  return !frames.empty() && std::holds_alternative<TypeFrame>(frames.back());
}

const Frame& Kont::topClosure() const {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  return std::get<Frame>(frames.back());
}

Frame& Kont::topClosure() {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  return std::get<Frame>(frames.back());
}

const TypeFrame& Kont::topType() const {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  return std::get<TypeFrame>(frames.back());
}

void Kont::push(Frame frame) { frames.push_back(std::move(frame)); }

void Kont::push(TypeFrame frame) { frames.push_back(std::move(frame)); }

void Kont::insertUnderTop(TypeFrame frame) {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  frames.insert(frames.end() - 1, std::move(frame));
}

void Kont::pop() {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  frames.pop_back();
}

void Kont::replaceTop(Frame frame) {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  frames.back() = std::move(frame);
}

// -------------------------------------------------------------- ClassTable

ClassTable::ClassTable(const SoundProgram& program) {
  for (const auto& each : program.linkedProgram().classDefinitions()) {
    const auto& definition = static_cast<const l3::classy::Class&>(*each);
    classes[definition.className()] = &definition;
  }
  types = program.classTypes();
}

bool ClassTable::defines(const std::string& className) const {
  return classes.count(className) != 0;
}

const l3::classy::Class& ClassTable::definitionOf(const std::string& className) const {
  const auto found = classes.find(className);
  if (found == classes.end()) {
    throw std::out_of_range("class " + className + " is not defined");
  }
  return *found->second;
}

std::shared_ptr<const Shape> ClassTable::typeOfClass(const std::string& className) const {
  const auto found = types.find(className);
  return found == types.end() ? std::shared_ptr<const Shape>{} : found->second;
}

// ----------------------------------------------------------------- Machine

State load(const l3::classy::Program& program) {
  return State{Control{Search{}}, Store{}, Kont::of(program)};
}

bool isFinal(const State& state) {
  if (std::holds_alternative<Failure>(state.control)) {
    return true;
  }
  return std::holds_alternative<Value>(state.control) && state.kont.empty();
}

State transition(const State& state, const ClassTable& classes) {
  if (std::holds_alternative<Search>(state.control)) {
    return searchNext(state, classes);
  }

  if (const auto* expr = std::get_if<const l3::classy::Expr*>(&state.control)) {
    if ((*expr)->kind() == l3::classy::METHOD_CALL) {
      return enterMethodCall(state, static_cast<const l3::classy::MethodCall&>(**expr), classes, false);
    }
    const std::variant<Value, Failure> computed =
        evaluateAtom(**expr, state.kont.topClosure().environment(), state.store, classes);
    State next = state;
    if (const auto* failure = std::get_if<Failure>(&computed)) {
      next.control = *failure;
    } else {
      next.control = std::get<Value>(computed);
    }
    return next;
  }

  return deliverValue(state);
}

Outcome unload(const State& state) {
  if (!isFinal(state)) {
    throw std::logic_error("unload requires a final state");
  }
  if (const auto* failure = std::get_if<Failure>(&state.control)) {
    return Outcome{*failure};
  }
  return Outcome{std::get<Value>(state.control)};
}

Machine::Machine(const SoundProgram& program) : program(program), classes(program) {}

Outcome Machine::run() {
  State state = load(program.linkedProgram());
  stepCount = 0;
  deepestDepth = state.kont.depth();
  while (!isFinal(state)) {
    state = transition(state, classes);
    ++stepCount;
    if (state.kont.depth() > deepestDepth) {
      deepestDepth = state.kont.depth();
    }
  }
  return unload(state);
}

}
