/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * CESK machine for well-formed and valid Core programs.
 *
 * Registers:
 *   C (Control)      expression to evaluate, computed number, search marker, or failure
 *   E (Environment)  variable -> location
 *   S (Store)        location -> numeric value
 *   K (Kontinuation) stack of closures, each a pending (declarations* statements* return-expression)
 *
 * Environment and store are separated so a block can re-declare a name with a fresh
 * location without mutating the outer binding.
 *
 * A closure is one continuation frame: declarations, statements, an optional return
 * expression, and the environment captured when it was created. A null return expression
 * means "no return value" (a block frame).
 */
#if !defined(L2_CESK_MACHINE_H)
#define L2_CESK_MACHINE_H

#include <deque>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include "ast/AstNode.h"
#include "ast/Declaration.h"
#include "ast/Expr.h"
#include "ast/Program.h"

namespace l2 {

using Location = int;
using Env = std::map<std::string, Location>;
using Store = std::map<Location, double>;

/* Runtime error with a descriptive message. */
struct Failure {
  std::string message;
};

/* Control sentinel: machine is searching for the next instruction. */
struct Search {};

using Control = std::variant<Search, const Expr*, double, Failure>;
using Outcome = std::variant<double, Failure>;

/* One continuation frame. stmts contains Statement/Block nodes. */
struct Closure {
  std::vector<const Declaration*> defs;
  std::deque<const AstNode*> stmts;
  /* nullptr means no return expression (block frame). */
  const Expr* ret = nullptr;
  Env env;
};

class Kont {
public:
  Kont() = default;
  explicit Kont(const Program& program);

  bool empty() const { return frames.empty(); }
  std::size_t size() const { return frames.size(); }

  const Closure& top() const;
  Closure& top();

  void pop();
  void push(Closure frame);

private:
  /* Back is the stack top. */
  std::vector<Closure> frames;
};

struct State {
  Control control;
  Env env;
  Store store;
  Kont kont;
};

/* Load a program: C=Search, empty E/S, and K contains the program closure. */
State load(const Program& program);

bool isFinal(const State& state);

/* One transition step. Final states are returned unchanged. */
State transition(const State& state);

/* Unload a final state to a value or failure. */
Outcome unload(const State& state);

/* load -> transition* -> unload. */
Outcome runProgram(const Program& program);

/* Evaluate an expression against env/store. Variables must already be bound. */
std::variant<double, Failure> evaluate(const Expr& expr, const Env& env, const Store& store);

}  // namespace l2

#endif
