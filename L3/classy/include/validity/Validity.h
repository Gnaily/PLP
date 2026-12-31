/**
 * Static validity checks:
 * 1. class names are pairwise distinct across the program;
 * 2. within a class, fields, methods and method parameters are pairwise distinct;
 * 3. every className refers to a defined class and every variable is in scope.
 *
 * Other checks (field/method existence, arity) are not static here: field lookup depends
 * on dynamic type and arity is reported by the machine as a runtime error.
 * Errors carry no source position because the S-expression layer discards positions.
 */
#if !defined(L3_CLASSY_VALIDITY_H)
#define L3_CLASSY_VALIDITY_H

#include <stdexcept>
#include <string>

#include "classy/include/ast/Ast.h"

namespace l3::classy {

/* Separate types so the CLI can print distinct verdicts for duplicate vs undeclared names. */
class DuplicateNameError : public std::runtime_error {
public:
  explicit DuplicateNameError(const std::string& message) : std::runtime_error(message) {}
};

class UndeclaredNameError : public std::runtime_error {
public:
  explicit UndeclaredNameError(const std::string& message) : std::runtime_error(message) {}
};

/* Precondition: program parsed successfully. Throws one of the two errors above. */
void checkValidity(const Program& program);

}

#endif
