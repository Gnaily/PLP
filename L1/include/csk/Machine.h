/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * CSK abstract machine: executable semantics for Bare Bones.
 *
 * A state has three registers:
 *
 *   C (Control)      expression to evaluate, computed number, search sentinel, or failure
 *   S (Store)        variable name -> number
 *   K (Kontinuation) remaining statements plus the trailing expression to evaluate
 *
 * K has the same shape as Program: Statement* followed by one Expression, (stmt* e).
 * Statements in K are read-only pointers into the AST, so a state can be copied freely
 * and the machine never mutates AST nodes.
 *
 * Three invariants:
 * - a statement stays in K while its expression is evaluated and is popped when the value lands;
 * - after popping an if0 or while0, the branch or loop body is prepended to the remaining
 *   statements in its original order;
 * - while a while0 continues, its body runs first, then the while0 itself, then the rest.
 */
#if !defined(L1_CSK_MACHINE_H)
#define L1_CSK_MACHINE_H

#include <map>
#include <string>
#include <variant>
#include <vector>

#include "ast/AstNode.h"
#include "ast/Expr.h"
#include "ast/Program.h"

namespace csk {

using Store = std::map<std::string, double>;

/* Run-time failure with a readable message, not an error code. */
struct Failure {
  std::string message;
};

/* Sentinel in C: the machine is searching for the next thing to evaluate. */
struct Search {};

using Control = std::variant<Search, const ast::Expr*, double, Failure>;
using Outcome = std::variant<double, Failure>;

class Kont {
public:
  Kont(std::vector<const ast::AstNode*> statements, const ast::AstNode* expression);

  static Kont of(const ast::Program& program);

  bool hasStatement() const { return !stmts.empty(); }

  /* Precondition: hasStatement() */
  const ast::AstNode& nextStatement() const;

  /* Drop the first statement. Precondition: hasStatement() */
  Kont rest() const;

  /* b @ stmt*: prepend statements in their original order */
  Kont pushFront(const std::vector<const ast::AstNode*>& prefix) const;

  const ast::AstNode& expression() const;

private:
  std::vector<const ast::AstNode*> stmts;
  const ast::AstNode* expr;
};

struct State {
  Control control;
  Store store;
  Kont kont;
};

/* Three state forms: initial, intermediate, and final. These thin wrappers
 * describe what each form can do; data stays State and stepping stays transition. */

/* Final: C holds a number or failure and K has no statements. Only the outcome
 * is still needed, so S is dropped. */
class FinalState {
public:
  explicit FinalState(Outcome outcome);

  const Outcome& outcome() const { return result; }

private:
  Outcome result;
};

/* Intermediate: all three registers may still matter; evaluation and landing happen here. */
class IntermediateState {
public:
  explicit IntermediateState(State registers);

  const Control& control() const { return registers.control; }
  const Store& store() const { return registers.store; }
  const Kont& kont() const { return registers.kont; }

  bool isFinal() const;
  IntermediateState step() const;  // returns itself when final
  FinalState settle() const;       // precondition: isFinal()

private:
  State registers;
};

/* Initial: only holds the Program; C/S/K are produced by start(). */
class InitialState {
public:
  explicit InitialState(const ast::Program& program);

  IntermediateState start() const;

private:
  const ast::Program& program;
};

/* load: put statements in K, set C to Search, and leave S empty. */
State load(const ast::Program& program);

/* Final: C holds Failure, or C holds a number and K has no statements. */
bool isFinal(const State& state);

/* One step; returns the state unchanged when final. */
State transition(const State& state);

/* Final state -> number or Failure. Precondition: isFinal(state). */
Outcome unload(const State& state);

/* load -> transition until final -> unload. */
Outcome run(const ast::Program& program);

/* Evaluate an expression against store only. */
std::variant<double, Failure> evaluate(const ast::AstNode& expr, const Store& store);

/* Expand a block into statements: SingleBlock -> one, BlockSeq -> all in order. */
std::vector<const ast::AstNode*> blockStatements(const ast::AstNode& block);

}  // namespace csk

#endif
