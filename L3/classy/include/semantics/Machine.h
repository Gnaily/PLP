/**
 * Classy CESK machine.
 *
 *   C (Control)       expression to evaluate, value just computed, search marker `:`, or error
 *   E (Environment)   variable name -> location (one per closure, not a register)
 *   S (Store)         location -> value
 *   K (Continuation)  closure stack: remaining Statement* + tail expression + environment
 *
 * Environments map names to locations rather than values, so aliasing and field
 * mutation are visible through multiple references. K is a stack of closures: a method
 * call switches/pushes a closure, and its tail expression's value returns to the call
 * site without a separate return rule.
 */
#if !defined(L3_CLASSY_MACHINE_H)
#define L3_CLASSY_MACHINE_H

#include <string>
#include <variant>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "classy/include/semantics/Runtime.h"

namespace l3::classy {

/* Runtime error: explains which condition failed. */
struct Failure {
  std::string message;
};

/* `:`: the machine is fetching the next instruction. */
struct Search {};

using Control = std::variant<Search, const Expr*, Value, Failure>;
using Outcome = std::variant<Value, Failure>;

/* A closure. Block frames have no tail expression, so returning() is false. */
class Frame {
public:
  Frame(std::vector<const AstNode*> statements, const AstNode* expression, Env env);

  bool hasStatement() const { return cursor < stmts.size(); }
  /* Precondition: hasStatement() */
  const AstNode& nextStatement() const;
  void advance() { ++cursor; }

  bool returning() const { return expr != nullptr; }
  /* Precondition: returning() */
  const AstNode& returnExpression() const;

  const Env& environment() const { return env; }
  Env& environment() { return env; }

private:
  std::vector<const AstNode*> stmts;
  size_t cursor = 0;
  const AstNode* expr;
  Env env;
};

class Kont {
public:
  /* Program -> single closure: declarations, statements and tail expression, empty env. */
  static Kont of(const Program& program);

  bool empty() const { return frames.empty(); }
  const Frame& top() const;
  Frame& top();
  void push(Frame frame) { frames.push_back(std::move(frame)); }
  void pop();
  void replaceTop(Frame frame);
  size_t depth() const { return frames.size(); }

private:
  std::vector<Frame> frames;
};

struct State {
  Control control;
  Store store;
  Kont kont;
};

/* load: class definitions become the class table; K holds the program closure, C is `:`, S is empty. */
State load(const Program& program);

/* Final: C holds an error, or C holds a value and K is empty. */
bool isFinal(const State& state);

/* One transition step. Precondition: not final. */
State transition(const State& state, const ClassTable& classes);

/* Final state -> value or error; precondition: isFinal(state). */
Outcome unload(const State& state);

/* load -> transition to final -> unload. Tracks deepestK and steps. */
class Machine {
public:
  explicit Machine(const Program& program);

  Outcome run();
  size_t steps() const { return stepCount; }
  size_t deepestK() const { return deepestDepth; }

private:
  const Program& program;
  ClassTable classes;
  size_t stepCount = 0;
  size_t deepestDepth = 0;
};

}

#endif
