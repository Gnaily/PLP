/**
 * Type checking with union types.
 *
 * Four rules use subsumption / unions:
 *   method return: Tr subsumes Tbdy
 *   call arguments: Tfj subsumes Tj
 *   assignment / field mutation: right-hand type is subsumed
 *   conditional / loop: when the test is (o isa C), split o's type by C's Shape into
 *   the two branches via splitType
 *
 * isa only requires a non-REAL object and visible class, so union-typed objects can be
 * tested. Field access and method calls still require a Shape receiver (narrow union
 * first). Errors throw TypeError.
 */
#if !defined(L3_MIXED_TYPE_CHECK_H)
#define L3_MIXED_TYPE_CHECK_H

#include <stdexcept>
#include <string>

#include "mixed/include/ast/MixedSystem.h"
#include "mixed/include/ast/Type.h"

namespace l3::mixed {

/* Type error; CLI prints "type error" and writes details to stderr. */
class TypeError : public std::runtime_error {
public:
  explicit TypeError(const std::string& message) : std::runtime_error(message) {}
};

/* Split type by Shape base into two branches: if type is a union containing base, matched is that branch and rest is the other; otherwise both fall back to type. Pure data transform. */
struct Split {
  Type matched;
  Type rest;
};

Split splitType(const Type& type, const Shape& base);

/* Precondition: system passed parsing and validity checks. Only typed modules and the body are checked; untyped modules are trusted. Returns normally iff every typed module matches its Shape and the body has type REAL. */
void checkTypes(const MixedSystem& system);

}

#endif
