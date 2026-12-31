#include "classy/include/semantics/Machine.h"

#include <stdexcept>
#include <utility>

#include "classy/include/semantics/Instructions.h"
#include "classy/include/semantics/Numbers.h"

namespace l3::classy {
namespace {

Value lookupVariable(const std::string& variable, const Env& env, const Store& store) {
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

/* Atomic evaluation: new, field access and isa are single steps since operands are variables. Method calls switch closures and are handled in transition. */
std::variant<Value, Failure> evaluateAtom(const Expr& expr, const Env& env, const Store& store,
                                          const ClassTable& classes) {
  switch (expr.kind()) {
    case NUM:
      return Value{static_cast<const Num&>(expr).value()};

    case VAR:
      return Value{lookupVariable(static_cast<const Var&>(expr).value(), env, store)};

    case BIN_OP: {
      const auto& binOp = static_cast<const BinOp&>(expr);
      const Value left = lookupVariable(binOp.leftOperand(), env, store);
      const Value right = lookupVariable(binOp.rightOperand(), env, store);

      if (binOp.operation() == BinOpKind::EQ) {
        /* Two numbers compare basically equal; objects compare by identity; number vs object is always 1.0. */
        if (const auto* m = std::get_if<double>(&left)) {
          if (const auto* n = std::get_if<double>(&right)) {
            return Value{compareSame(*m, *n)};
          }
          return Value{1.0};
        }
        if (const auto* a = std::get_if<ObjectRef>(&left)) {
          if (const auto* b = std::get_if<ObjectRef>(&right)) {
            return Value{a->get() == b->get() ? 0.0 : 1.0};
          }
          return Value{1.0};
        }
      }

      const auto* m = std::get_if<double>(&left);
      const auto* n = std::get_if<double>(&right);
      if (m == nullptr || n == nullptr) {
        return Failure{"(" + binOp.leftOperand() + " " + (binOp.operation() == BinOpKind::ADD ? "+" : "/") +
            " " + binOp.rightOperand() + ") operand is not a number"};
      }
      if (binOp.operation() == BinOpKind::ADD) {
        return Value{*m + *n};
      }
      if (areBasicallyEqual(*n, 0.0)) {
        return Failure{"(" + binOp.leftOperand() + " / " + binOp.rightOperand() + ") divisor is basically 0.0"};
      }
      return Value{*m / *n};
    }

    case NEW: {
      const auto& creation = static_cast<const New&>(expr);
      if (!classes.defines(creation.classOf())) {
        return Failure{"class " + creation.classOf() + " is not defined"};
      }
      std::vector<Value> fieldValues;
      fieldValues.reserve(creation.arguments().size());
      for (const auto& each : creation.arguments()) {
        fieldValues.push_back(lookupVariable(each, env, store));
      }

      const Class& definition = classes.definitionOf(creation.classOf());
      if (fieldValues.size() != definition.fieldNames().size()) {
        return Failure{"(new " + creation.classOf() + " (" + std::to_string(fieldValues.size()) +
            " arguments)) but the class declares " + std::to_string(definition.fieldNames().size()) + " fields"};
      }
      return Value{makeInstance(definition, fieldValues)};
    }

    case FIELD_GET: {
      const auto& access = static_cast<const FieldGet&>(expr);
      const Value target = lookupVariable(access.objectRef(), env, store);
      if (!isObject(target)) {
        return Failure{"(" + access.objectRef() + " --> " + access.fieldName() + ") target is not an object"};
      }
      const Object& object = *objectOf(target);
      if (!object.hasField(access.fieldName())) {
        return Failure{"class " + object.classOf() + " has no field " + access.fieldName()};
      }
      return object.readField(access.fieldName());
    }

    case ISA: {
      const auto& check = static_cast<const Isa&>(expr);
      const Value target = lookupVariable(check.objectRef(), env, store);
      if (!isObject(target)) {  // Not an object, so not an instance of the class.
          return Value{1.0};
      }
      return Value{objectOf(target)->classOf() == check.classOf() ? 0.0 : 1.0};
    }

    default:
      throw std::logic_error("evaluateAtom received a method call");
  }
}

State enterBlock(State state, const AstNode& block) {
  /* A block is a scope: copy the environment so its definitions stay local. */
  Env child = state.kont.top().environment();
  state.kont.push(Frame(blockInstructions(block), nullptr, std::move(child)));
  state.control = Search{};
  return state;
}

/* Method call switches closures. If the call is the current closure's tail expression, replace it with the callee closure; otherwise push a new closure and return to the caller's statement. */
State enterMethodCall(const State& state, const MethodCall& call, const ClassTable& classes, bool tail) {
  const Env& callerEnv = state.kont.top().environment();
  const Value target = lookupVariable(call.objectRef(), callerEnv, state.store);
  if (!isObject(target)) {
    return failed(state, "(" + call.objectRef() + " --> " + call.methodName() + ") target is not an object");
  }

  const Object& object = *objectOf(target);
  const Class& definition = classes.definitionOf(object.classOf());
  const Method* method = nullptr;
  for (const auto& each : definition.methodDefinitions()) {
    const auto& candidate = static_cast<const Method&>(*each);
    if (candidate.methodName() == call.methodName()) {
      method = &candidate;
    }
  }
  if (method == nullptr) {
    return failed(state, "class " + object.classOf() + " has no method " + call.methodName());
  }
  if (method->parameters().size() != call.arguments().size()) {
    return failed(state, "method " + call.methodName() + " expects " + std::to_string(method->parameters().size()) +
        " arguments, got " + std::to_string(call.arguments().size()));
  }

  /* Evaluate arguments in the caller environment before switching environments. */
  std::vector<Value> argumentValues;
  argumentValues.reserve(call.arguments().size());
  for (const auto& each : call.arguments()) {
    argumentValues.push_back(lookupVariable(each, callerEnv, state.store));
  }

  State next = state;
  Env calleeEnv;
  /* `this` is an ordinary implicit variable: allocate a fresh location for the target object. */
  calleeEnv.bind("this", next.store.allocate(target));
  for (size_t i = 0; i < method->parameters().size(); ++i) {
    calleeEnv.bind(method->parameters()[i], next.store.allocate(argumentValues[i]));
  }

  Frame frame(methodInstructions(*method), method->expression().get(), std::move(calleeEnv));
  if (tail) {
    next.kont.replaceTop(std::move(frame));
  } else {
    next.kont.push(std::move(frame));
  }
  next.control = Search{};
  return next;
}

State searchNext(const State& state, const ClassTable& classes) {
  const Frame& frame = state.kont.top();

  if (!frame.hasStatement()) {
    if (!frame.returning()) {
      State next = state;  // Block finished: pop its closure and resume the caller's `:`.
      next.kont.pop();
      return next;
    }
    const Expr& expr = asExpression(&frame.returnExpression(), "return expression");
    if (expr.kind() == METHOD_CALL) {
      return enterMethodCall(state, static_cast<const MethodCall&>(expr), classes, true);
    }
    State next = state;
    next.control = &expr;
    return next;
  }

  const AstNode& stmt = frame.nextStatement();
  const Expr* pending = nullptr;
  switch (stmt.kind()) {
    case ASSIGN:
      pending = &asExpression(static_cast<const Assign&>(stmt).expression().get(), "assignment right-hand side");
      break;
    case DECLARATION:
      pending = &asExpression(static_cast<const Declaration&>(stmt).expression().get(), "def right-hand side");
      break;
    case IF:
      pending = &asExpression(static_cast<const If&>(stmt).condition().get(), "if0 condition");
      break;
    case WHILE:
      pending = &asExpression(static_cast<const While&>(stmt).condition().get(), "while0 condition");
      break;
    case FIELD_SET:
      pending = &asExpression(static_cast<const FieldSet&>(stmt).expression().get(), "field assignment right-hand side");
      break;
    default:
      throw std::logic_error("statement: unrecognized instruction");
  }
  State next = state;
  next.control = pending;
  return next;
}

/* Value arrives at the top frame to be consumed by its next statement. */
State deliverValue(const State& state) {
  const Value value = std::get<Value>(state.control);
  const Frame& frame = state.kont.top();

  if (!frame.hasStatement()) {
    /* Value is this closure's return value: pop the frame and leave the value in C for the caller. */
    State next = state;
    next.kont.pop();
    return next;
  }

  State next = state;
  const AstNode& stmt = frame.nextStatement();

  switch (stmt.kind()) {
    case ASSIGN: {
      const auto& assign = static_cast<const Assign&>(stmt);
      next.store.write(next.kont.top().environment().locate(assign.variable()), value);
      next.kont.top().advance();
      next.control = Search{};
      return next;
    }
    case DECLARATION: {
      const auto& declaration = static_cast<const Declaration&>(stmt);
      const Loc fresh = next.store.allocate(value);
      next.kont.top().environment().bind(declaration.variable(), fresh);
      next.kont.top().advance();
      next.control = Search{};
      return next;
    }
    case FIELD_SET: {
      const auto& mutation = static_cast<const FieldSet&>(stmt);
      const Value target = lookupVariable(mutation.objectRef(), next.kont.top().environment(), next.store);
      if (!isObject(target)) {
        return failed(state, "field assignment target is not an object");
      }
      Object& object = *objectOf(target);
      if (!object.hasField(mutation.fieldName())) {
        return failed(state, "class " + object.classOf() + " has no field " + mutation.fieldName());
      }
      object.writeField(mutation.fieldName(), value);
      next.kont.top().advance();
      next.control = Search{};
      return next;
    }
    case IF: {
      const auto& branch = static_cast<const If&>(stmt);
      /* If0 takes the then-branch only when the value is a number and basically 0.0; otherwise else. */
      const auto* n = std::get_if<double>(&value);
      const bool conditionHolds = n != nullptr && areBasicallyEqual(*n, 0.0);
      const AstNode& chosen = conditionHolds ? *branch.consequent() : *branch.alternative();
      State entered = next;
      entered.kont.top().advance();
      return enterBlock(std::move(entered), chosen);
    }
    case WHILE: {
      const auto& loop = static_cast<const While&>(stmt);
      const auto* n = std::get_if<double>(&value);
      if (n == nullptr || !areBasicallyEqual(*n, 0.0)) {
        next.kont.top().advance();  // Condition no longer holds: discard the loop.
        next.control = Search{};
        return next;
      }
      /* Push the loop body as a closure; while0 stays in place to re-evaluate afterward. */
      return enterBlock(std::move(next), *loop.loopBody());
    }
    default:
      throw std::logic_error("statement: unrecognized instruction");
  }
}

}

// ------------------------------------------------------------------- Frame

Frame::Frame(std::vector<const AstNode*> statements, const AstNode* expression, Env env)
    : stmts(std::move(statements)), expr(expression), env(std::move(env)) {}

const AstNode& Frame::nextStatement() const {
  if (!hasStatement()) {
    throw std::logic_error("closure has no remaining statements");
  }
  return *stmts[cursor];
}

const AstNode& Frame::returnExpression() const {
  if (!returning()) {
    throw std::logic_error("closure has no tail expression");
  }
  return *expr;
}

// -------------------------------------------------------------------- Kont

Kont Kont::of(const Program& program) {
  std::vector<const AstNode*> instructions;
  instructions.reserve(program.declarations().size() + program.statements().size());
  for (const auto& each : program.declarations()) {
    instructions.push_back(each.get());
  }
  for (const auto& each : program.statements()) {
    instructions.push_back(each.get());
  }
  Kont kont;
  kont.push(Frame(std::move(instructions), program.expression().get(), Env{}));
  return kont;
}

const Frame& Kont::top() const {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  return frames.back();
}

Frame& Kont::top() {
  if (frames.empty()) {
    throw std::logic_error("K is empty");
  }
  return frames.back();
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

// ----------------------------------------------------------------- Machine

State load(const Program& program) { return State{Control{Search{}}, Store{}, Kont::of(program)}; }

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

  if (const auto* expr = std::get_if<const Expr*>(&state.control)) {
    if ((*expr)->kind() == METHOD_CALL) {
      return enterMethodCall(state, static_cast<const MethodCall&>(**expr), classes, false);
    }
    const std::variant<Value, Failure> computed =
        evaluateAtom(**expr, state.kont.top().environment(), state.store, classes);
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

Machine::Machine(const Program& program) : program(program), classes(program) {}

Outcome Machine::run() {
  State state = load(program);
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
