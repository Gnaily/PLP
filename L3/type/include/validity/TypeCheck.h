/**
 * Type checking.
 *
 * One function per judgment shape:
 *   system -> checkTypes; module/import/body/block -> checkBody/checkBlock;
 *   class -> checkClass; method -> checkMethod; statements -> checkStatement;
 *   expressions -> checkExpression.
 *
 * Variable declarations have no explicit type: the type is inferred from the initializer
 * and recorded in the type environment. Errors throw TypeError with the class/method/
 * name and expected vs actual types.
 */
#if !defined(L3_TYPE_TYPE_CHECK_H)
#define L3_TYPE_TYPE_CHECK_H

#include <stdexcept>
#include <string>

#include "type/include/ast/TypedSystem.h"

namespace l3::type {

/* Type error; CLI prints "type error" and writes details to stderr. */
class TypeError : public std::runtime_error {
public:
  explicit TypeError(const std::string& message) : std::runtime_error(message) {}
};

/* Precondition: system passed parsing and validity checks. Returns normally iff each module matches its Shape and the body has type REAL. */
void checkTypes(const TypedSystem& system);

}

#endif
