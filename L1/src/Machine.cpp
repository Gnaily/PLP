/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "csk/Machine.h"

#include <stdexcept>
#include <utility>

#include "ast/Block.h"
#include "ast/Stmt.h"
#include "csk/Numbers.h"

namespace csk {
namespace {

[[noreturn]] void badNode(const std::string& place) {
  throw std::logic_error("unexpected node kind at " + place + " (possible only when parsing failed)");
}

const ast::Expr& asExpression(const ast::AstNode* node, const std::string& place) {
  if (node == nullptr) {
    throw std::logic_error("null node at " + place);
  }
  switch (node->kind()) {
    case ast::NUM:
    case ast::VAR:
    case ast::BIN_OP:
      return static_cast<const ast::Expr&>(*node);
    default:
      badNode(place);
  }
}

}  // namespace

// ---------------------------------------------------------------- Kont

Kont::Kont(std::vector<const ast::AstNode*> statements, const ast::AstNode* expression)
    : stmts(std::move(statements)), expr(expression) {}

Kont Kont::of(const ast::Program& program) {
  std::vector<const ast::AstNode*> statements;
  statements.reserve(program.statements().size());
  for (const auto& statement : program.statements()) statements.push_back(statement.get());
  return Kont(std::move(statements), program.expression().get());
}

const ast::AstNode& Kont::nextStatement() const {
  if (stmts.empty()) {
    throw std::logic_error("K has no statements");
  }
  return *stmts.front();
}

Kont Kont::rest() const {
  return Kont(std::vector<const ast::AstNode*>(stmts.begin() + 1, stmts.end()), expr);
}

Kont Kont::pushFront(const std::vector<const ast::AstNode*>& prefix) const {
  std::vector<const ast::AstNode*> next(prefix);
  next.insert(next.end(), stmts.begin(), stmts.end());
  return Kont(std::move(next), expr);
}

const ast::AstNode& Kont::expression() const { return *expr; }

// ---------------------------------------------------------------- blocks

std::vector<const ast::AstNode*> blockStatements(const ast::AstNode& block) {
  switch (block.kind()) {
    case ast::SINGLE_BLOCK: {
      const auto& single = static_cast<const ast::SingleBlock&>(block);
      return {single.statement().get()};
    }
    case ast::BLOCK_SEQ: {
      const auto& seq = static_cast<const ast::BlockSeq&>(block);
      std::vector<const ast::AstNode*> statements;
      statements.reserve(seq.statements().size());
      for (const auto& statement : seq.statements()) statements.push_back(statement.get());
      return statements;
    }
    default:
      badNode("Block");
  }
}

// ---------------------------------------------------------------- evaluation

std::variant<double, Failure> evaluate(const ast::AstNode& expr, const Store& store) {
  switch (expr.kind()) {
    case ast::NUM:
      return static_cast<const ast::Num&>(expr).value();

    case ast::VAR: {
      const std::string& name = static_cast<const ast::Var&>(expr).value();
      const auto it = store.find(name);
      if (it == store.end()) {
        return Failure{"variable " + name + " has no value"};
      }
      return it->second;
    }

    case ast::BIN_OP: {
      const auto& binOp = static_cast<const ast::BinOp&>(expr);
      const std::string& left = binOp.leftOperand();
      const std::string& right = binOp.rightOperand();
      const auto leftIt = store.find(left);
      const auto rightIt = store.find(right);
      if (leftIt == store.end() || rightIt == store.end()) {
        const std::string& missing = leftIt == store.end() ? left : right;
        return Failure{"variable " + missing + " in (" + left + " " + right + ") has no value"};
      }
      const double m = leftIt->second;
      const double n = rightIt->second;

      switch (binOp.operation()) {
        case ast::BinOpKind::ADD:
          return m + n;
        case ast::BinOpKind::DIV:
          if (areBasicallyEqual(n, 0.0)) {
            return Failure{"divisor (" + left + " / " + right + ") is basically 0.0"};
          }
          return m / n;
        case ast::BinOpKind::EQ:
          return compareSame(m, n);
      }
      break;
    }

    default:
      badNode("Expression");
  }
  throw std::logic_error("unexpected Expression kind");
}

// ---------------------------------------------------------------- machine

State load(const ast::Program& program) { return State{Search{}, Store{}, Kont::of(program)}; }

bool isFinal(const State& state) {
  if (std::holds_alternative<Failure>(state.control)) {
    return true;
  }
  return std::holds_alternative<double>(state.control) && !state.kont.hasStatement();
}

State transition(const State& state) {
  if (isFinal(state)) {
    return state;
  }

  // Search: C holds the sentinel, so fetch the expression needed by the head of K.
  if (std::holds_alternative<Search>(state.control)) {
    if (!state.kont.hasStatement()) {
      // All statements are done; evaluate the trailing program expression.
      const ast::Expr& expr = asExpression(&state.kont.expression(), "program expression");
      return State{&expr, state.store, state.kont};
    }
    const ast::AstNode& first = state.kont.nextStatement();
    switch (first.kind()) {
      case ast::ASSIGN: {
        const auto& assign = static_cast<const ast::Assign&>(first);
        const ast::Expr& rhs = asExpression(assign.expression().get(), "assignment RHS");
        return State{&rhs, state.store, state.kont};  // statement stays in K until its value lands
      }
      case ast::IF: {
        const auto& ifStatement = static_cast<const ast::If&>(first);
        const ast::Expr& test = asExpression(ifStatement.condition().get(), "if0 condition");
        return State{&test, state.store, state.kont};
      }
      case ast::WHILE: {
        const auto& whileStatement = static_cast<const ast::While&>(first);
        const ast::Expr& test = asExpression(whileStatement.condition().get(), "while0 condition");
        return State{&test, state.store, state.kont};
      }
      default:
        badNode("Statement");
    }
  }

  // Evaluate: C holds an expression; compute a number or Failure.
  if (const auto* expr = std::get_if<const ast::Expr*>(&state.control)) {
    std::variant<double, Failure> result = evaluate(**expr, state.store);
    if (const auto* failure = std::get_if<Failure>(&result)) {
      return State{*failure, state.store, state.kont};
    }
    return State{std::get<double>(result), state.store, state.kont};
  }

  // Land: C holds a number; hand it to the statement at the head of K.
  const double value = std::get<double>(state.control);
  const ast::AstNode& first = state.kont.nextStatement();
  const Kont rest = state.kont.rest();

  switch (first.kind()) {
    case ast::ASSIGN: {
      const auto& assign = static_cast<const ast::Assign&>(first);
      Store store = state.store;
      store[assign.variable()] = value;
      return State{Search{}, std::move(store), rest};
    }
    case ast::IF: {
      const auto& ifStatement = static_cast<const ast::If&>(first);
      const ast::AstNode& branch = areBasicallyEqual(value, 0.0) ? *ifStatement.consequent()
                                                                 : *ifStatement.alternative();
      return State{Search{}, state.store, rest.pushFront(blockStatements(branch))};
    }
    case ast::WHILE: {
      const auto& whileStatement = static_cast<const ast::While&>(first);
      if (!areBasicallyEqual(value, 0.0)) {
        return State{Search{}, state.store, rest};  // no longer basically 0.0: drop the loop
      }
      // Run the body first, then this while0 again, then the rest.
      const Kont withLoop = rest.pushFront({&first});
      return State{Search{}, state.store, withLoop.pushFront(blockStatements(*whileStatement.loopBody()))};
    }
    default:
      badNode("Statement");
  }
  throw std::logic_error("unexpected Statement kind");
}

// ---------------------------------------------------------------- three forms

FinalState::FinalState(Outcome outcome) : result(std::move(outcome)) {}

IntermediateState::IntermediateState(State registers) : registers(std::move(registers)) {}

bool IntermediateState::isFinal() const { return csk::isFinal(registers); }

IntermediateState IntermediateState::step() const { return IntermediateState{transition(registers)}; }

FinalState IntermediateState::settle() const { return FinalState{unload(registers)}; }

InitialState::InitialState(const ast::Program& program) : program(program) {}

IntermediateState InitialState::start() const { return IntermediateState{load(program)}; }

Outcome unload(const State& state) {
  if (!isFinal(state)) {
    throw std::logic_error("unload requires a final state");
  }
  if (const auto* failure = std::get_if<Failure>(&state.control)) {
    return *failure;
  }
  if (const auto* value = std::get_if<double>(&state.control)) {
    return *value;
  }
  throw std::logic_error("final state C is neither a number nor a failure");
}

Outcome run(const ast::Program& program) {
  const InitialState initial(program);
  IntermediateState current = initial.start();
  while (!current.isFinal()) current = current.step();
  return current.settle().outcome();
}

}  // namespace csk
