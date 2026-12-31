/**
 * Proxy-aware CESK machine.
 *
 * Same C/E/S/K shape as Classy's machine with three differences for typed-object
 * monitoring:
 * 1. Values include proxies; instance creation, field read/write, method call and
 *    return apply conform when the target is a proxy.
 * 2. K also holds type frames: a call to a proxy records the callee's return type on K
 *    and checks the result. Tail calls hence consume stack (measured by deepestK).
 * 3. isa unwraps proxies so distinct typed copies of the same untyped class can be
 *    distinguished.
 *
 * Runtime checks removed from Classy return for untyped objects: field/method
 * existence and arity can only be checked at runtime.
 */
#if !defined(L3_MIXED_PROXY_MACHINE_H)
#define L3_MIXED_PROXY_MACHINE_H

#include <map>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "classy/include/ast/Ast.h"
#include "classy/include/semantics/Runtime.h"
#include "mixed/include/ast/Type.h"
#include "mixed/include/semantics/Proxy.h"
#include "mixed/include/semantics/SoundLink.h"

namespace l3::mixed {

/* Runtime error: explains which condition failed. */
struct Failure {
  std::string message;
};

/* `:`: the machine is fetching the next instruction. */
struct Search {};

using Loc = l3::classy::Loc;

/* Store holds numbers, objects and proxies. */
class Store {
public:
  Loc allocate(Value value);
  Value read(Loc location) const;
  void write(Loc location, Value value);
  bool holds(Loc location) const;

private:
  std::map<Loc, Value> cells;
};

using Control = std::variant<Search, const l3::classy::Expr*, Value, Failure>;
using Outcome = std::variant<Value, Failure>;

/* A closure. */
class Frame {
public:
  Frame(std::vector<const l3::classy::AstNode*> statements, const l3::classy::AstNode* expression,
        l3::classy::Env env);

  bool hasStatement() const { return cursor < stmts.size(); }
  /* Precondition: hasStatement() */
  const l3::classy::AstNode& nextStatement() const;
  void advance() { ++cursor; }

  bool returning() const { return expr != nullptr; }
  /* Precondition: returning() */
  const l3::classy::AstNode& returnExpression() const;

  const l3::classy::Env& environment() const { return env; }
  l3::classy::Env& environment() { return env; }

private:
  std::vector<const l3::classy::AstNode*> stmts;
  size_t cursor = 0;
  const l3::classy::AstNode* expr;
  l3::classy::Env env;
};

/* Type frame: holds a return type, not a closure. */
class TypeFrame {
public:
  explicit TypeFrame(Type type) : typ(std::move(type)) {}
  const Type& type() const { return typ; }

private:
  Type typ;
};

/* Continuation stack: closures and type frames. */
class Kont {
public:
  static Kont of(const l3::classy::Program& program);

  bool empty() const { return frames.empty(); }
  bool topIsType() const;
  /* Precondition: non-empty and !topIsType() */
  const Frame& topClosure() const;
  Frame& topClosure();
  /* Precondition: non-empty and topIsType() */
  const TypeFrame& topType() const;

  void push(Frame frame);
  void push(TypeFrame frame);
  /* Insert a type frame below the top closure. */
  void insertUnderTop(TypeFrame frame);
  void pop();
  void replaceTop(Frame frame);
  size_t depth() const { return frames.size(); }

private:
  std::vector<std::variant<Frame, TypeFrame>> frames;
};

struct State {
  Control control;
  Store store;
  Kont kont;
};

/* Class definitions and the map of typed classes to Shapes. */
class ClassTable {
public:
  explicit ClassTable(const SoundProgram& program);

  bool defines(const std::string& className) const;
  /* Precondition: defines(className) */
  const l3::classy::Class& definitionOf(const std::string& className) const;
  /* Returns null when the class is untyped. */
  std::shared_ptr<const Shape> typeOfClass(const std::string& className) const;

private:
  std::map<std::string, const l3::classy::Class*> classes;
  std::map<std::string, std::shared_ptr<const Shape>> types;
};

/* load: class table is supplied to transition; K holds the program closure, C is `:`, S is empty. */
State load(const l3::classy::Program& program);

bool isFinal(const State& state);

/* One transition step. Precondition: not final. */
State transition(const State& state, const ClassTable& classes);

/* Final state -> value or error; precondition: isFinal(state). */
Outcome unload(const State& state);

class Machine {
public:
  explicit Machine(const SoundProgram& program);

  Outcome run();
  size_t steps() const { return stepCount; }
  /* Type frames count toward K depth. */
  size_t deepestK() const { return deepestDepth; }

private:
  const SoundProgram& program;
  ClassTable classes;
  size_t stepCount = 0;
  size_t deepestDepth = 0;
};

}

#endif
