/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "cesk/Machine.h"

#include <stdexcept>
#include <utility>

#include "ast/Block.h"
#include "ast/Declaration.h"
#include "cesk/Numbers.h"
#include "ast/Stmt.h"

namespace l2 {
namespace {

[[noreturn]] void badNode(const std::string& place) {
  throw std::logic_error(place + " has unexpected node kind");
}

const Expr& asExpression(const AstNode* node, const std::string& place) {
  if (node == nullptr) {
    throw std::logic_error(place + " is an empty slot");
  }
  switch (node->kind()) {
    case NUM:
    case VAR:
    case BIN_OP:
      return static_cast<const Expr&>(*node);
    default:
      badNode(place);
  }
}

const std::string& asVariableName(const NodePtr& node, const std::string& place) {
  if (node == nullptr) {
    throw std::logic_error(place + " is an empty slot");
  }
  if (node->kind() != VAR) {
    badNode(place);
  }
  return static_cast<const Var&>(*node).value();
}

const Block& asBlock(const NodePtr& node, const std::string& place) {
  if (node == nullptr) {
    throw std::logic_error(place + " is an empty slot");
  }
  if (node->kind() != SINGLE_BLOCK && node->kind() != BLOCK_SEQ) {
    badNode(place);
  }
  return static_cast<const Block&>(*node);
}

bool isBlock(const AstNode& node) {
  return node.kind() == SINGLE_BLOCK || node.kind() == BLOCK_SEQ;
}

/* Build a closure frame for a block statement. */
Closure closureOfBlock(const Block& block, const Env& env) {
  Closure frame;
  if (block.kind() == SINGLE_BLOCK) {
    frame.stmts.push_back(static_cast<const SingleBlock&>(block).statement().get());
  } else {
    const auto& seq = static_cast<const BlockSeq&>(block);
    for (const auto& decl : seq.declarations()) {
      frame.defs.push_back(static_cast<const Declaration*>(decl.get()));
    }
    for (const auto& stmt : seq.statements()) frame.stmts.push_back(stmt.get());
  }
  frame.env = env;
  return frame;
}

Location locationOf(const Env& env, const std::string& name) {
  const auto it = env.find(name);
  if (it == env.end()) {
    throw std::logic_error("unbound variable in machine (program not validated): " + name);
  }
  return it->second;
}

double valueOf(const Store& store, Location location, const std::string& name) {
  const auto it = store.find(location);
  if (it == store.end()) {
    throw std::logic_error("missing store location for variable (program not validated): " + name);
  }
  return it->second;
}

}  // namespace

// ---------------------------------------------------------------- Kont

Kont::Kont(const Program& program) {
  Closure frame;
  for (const auto& decl : program.declarations()) {
    frame.defs.push_back(static_cast<const Declaration*>(decl.get()));
  }
  for (const auto& stmt : program.statements()) frame.stmts.push_back(stmt.get());
  frame.ret = &asExpression(program.expression().get(), "program expression");
  frames.push_back(std::move(frame));
}

const Closure& Kont::top() const {
  if (frames.empty()) {
    throw std::logic_error("continuation stack is empty");
  }
  return frames.back();
}

Closure& Kont::top() {
  if (frames.empty()) {
    throw std::logic_error("continuation stack is empty");
  }
  return frames.back();
}

void Kont::pop() {
  if (frames.empty()) {
    throw std::logic_error("cannot pop empty continuation stack");
  }
  frames.pop_back();
}

void Kont::push(Closure frame) { frames.push_back(std::move(frame)); }

// ---------------------------------------------------------------- evaluation

std::variant<double, Failure> evaluate(const Expr& expr, const Env& env, const Store& store) {
  switch (expr.kind()) {
    case NUM:
      return static_cast<const Num&>(expr).value();

    case VAR: {
      const std::string& name = static_cast<const Var&>(expr).value();
      return valueOf(store, locationOf(env, name), name);
    }

    case BIN_OP: {
      const auto& binOp = static_cast<const BinOp&>(expr);
      const std::string& left = asVariableName(binOp.leftOperand(), "left operand");
      const std::string& right = asVariableName(binOp.rightOperand(), "right operand");
      const double m = valueOf(store, locationOf(env, left), left);
      const double n = valueOf(store, locationOf(env, right), right);

      switch (binOp.operation()) {
        case BinOpKind::ADD:
          return m + n;
        case BinOpKind::DIV:
          // Runtime failure: division by basically 0.0.
          if (areBasicallyEqual(n, 0.0)) {
            return Failure{"division by zero (basically 0.0): (" + left + " / " + right + ")"};
          }
          return m / n;
        case BinOpKind::EQ:
          return compareSame(m, n);
      }
      break;
    }

    default:
      badNode("Expression");
  }
  throw std::logic_error("unexpected expression kind");
}

// ---------------------------------------------------------------- machine

State load(const Program& program) { return State{Search{}, Env{}, Store{}, Kont(program)}; }

bool isFinal(const State& state) {
  if (std::holds_alternative<Failure>(state.control)) {
    return true;
  }
  return std::holds_alternative<double>(state.control) && state.kont.empty();
}

State transition(const State& state) {
  if (isFinal(state)) {
    return state;
  }

  // Search mode: inspect top closure.
  if (std::holds_alternative<Search>(state.control)) {
    const Closure& top = state.kont.top();

    // Declarations first: evaluate RHS, then bind.
    if (!top.defs.empty()) {
      const Declaration& decl = *top.defs.front();
      const Expr& rhs = asExpression(decl.expression().get(), "declaration initializer");
      return State{&rhs, state.env, state.store, state.kont};
    }

    if (!top.stmts.empty()) {
      const AstNode& first = *top.stmts.front();

      // Block statement: consume it and push a block closure.
      if (isBlock(first)) {
        State next = state;
        Closure frame = closureOfBlock(static_cast<const Block&>(first), next.env);
        next.kont.top().stmts.pop_front();
        next.kont.push(std::move(frame));
        return next;
      }

      switch (first.kind()) {
        case ASSIGN: {
          const auto& assign = static_cast<const Assign&>(first);
          const Expr& rhs = asExpression(assign.expression().get(), "assignment RHS");
          return State{&rhs, state.env, state.store, state.kont};
        }
        case IF: {
          const auto& ifStatement = static_cast<const If&>(first);
          const Expr& test = asExpression(ifStatement.condition().get(), "if0 condition");
          return State{&test, state.env, state.store, state.kont};
        }
        case WHILE: {
          const auto& whileStatement = static_cast<const While&>(first);
          const Expr& test = asExpression(whileStatement.condition().get(), "while0 condition");
          return State{&test, state.env, state.store, state.kont};
        }
        default:
          badNode("Statement");
      }
    }

    // No statements left: evaluate return expression if present.
    if (top.ret != nullptr) {
      return State{top.ret, state.env, state.store, state.kont};
    }

    // Block frame ($): pop and restore outer environment.
    if (state.kont.size() == 1) {
      throw std::logic_error("top-level closure has no return expression");
    }
    State next = state;
    next.kont.pop();
    next.env = next.kont.top().env;
    return next;
  }

  // Evaluation mode: compute expression to number/failure.
  if (const auto* expr = std::get_if<const Expr*>(&state.control)) {
    std::variant<double, Failure> result = evaluate(**expr, state.env, state.store);
    if (const auto* failure = std::get_if<Failure>(&result)) {
      return State{*failure, state.env, state.store, state.kont};
    }
    return State{std::get<double>(result), state.env, state.store, state.kont};
  }

  // Delivery mode: C is a value.
  const double value = std::get<double>(state.control);
  const Closure& top = state.kont.top();

  // Bind declaration value to a fresh location.
  if (!top.defs.empty()) {
    State next = state;
    Closure& frame = next.kont.top();
    const Declaration& decl = *frame.defs.front();
    const Location location = static_cast<Location>(next.store.size());

    frame.defs.erase(frame.defs.begin());
    frame.env[decl.variable()] = location;
    next.env = frame.env;
    next.store[location] = value;
    next.control = Search{};
    return next;
  }

  if (!top.stmts.empty()) {
    const AstNode& first = *top.stmts.front();
    if (isBlock(first)) {
      throw std::logic_error("block statement should be handled in search mode");
    }

    switch (first.kind()) {
      case ASSIGN: {
        const auto& assign = static_cast<const Assign&>(first);
        const std::string& name = asVariableName(assign.target(), "assignment target");
        const Location location = locationOf(state.env, name);

        State next = state;
        next.store[location] = value;
        next.kont.top().stmts.pop_front();
        next.control = Search{};
        return next;
      }
      case IF: {
        const auto& ifStatement = static_cast<const If&>(first);
        const Block& branch = areBasicallyEqual(value, 0.0)
                                  ? asBlock(ifStatement.consequent(), "if0 then branch")
                                  : asBlock(ifStatement.alternative(), "if0 else branch");

        State next = state;
        next.kont.top().stmts.pop_front();
        next.kont.top().stmts.push_front(&branch);
        next.control = Search{};
        return next;
      }
      case WHILE: {
        const auto& whileStatement = static_cast<const While&>(first);
        State next = state;
        if (areBasicallyEqual(value, 0.0)) {
          // Condition is basically 0.0: run body, then keep while.
          const AstNode* body = whileStatement.loopBody().get();
          const AstNode* again = &first;
          next.kont.top().stmts.pop_front();
          next.kont.top().stmts.push_front(again);
          next.kont.top().stmts.push_front(body);
        } else {
          next.kont.top().stmts.pop_front();
        }
        next.control = Search{};
        return next;
      }
      default:
        badNode("Statement");
    }
  }

  // Return expression value: pop frame, keep value in C.
  if (top.ret != nullptr) {
    State next = state;
    next.kont.pop();
    if (!next.kont.empty()) {
      next.env = next.kont.top().env;
    }
    return next;
  }

  throw std::logic_error("value delivered to a closure with no return expression");
}

Outcome unload(const State& state) {
  if (!isFinal(state)) {
    throw std::logic_error("unload() requires a final state");
  }
  if (const auto* failure = std::get_if<Failure>(&state.control)) {
    return *failure;
  }
  if (const auto* value = std::get_if<double>(&state.control)) {
    return *value;
  }
  throw std::logic_error("final control is neither value nor failure");
}

Outcome runProgram(const Program& program) {
  State current = load(program);
  while (!isFinal(current)) current = transition(current);
  return unload(current);
}

}  // namespace l2
