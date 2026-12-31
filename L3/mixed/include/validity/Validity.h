/**
 * Mixed validity checks:
 * 1. typed code reaches untyped modules only via timport;
 * 2. typed code does not timport the same untyped module with two different Shapes;
 * 3. timport targets only untyped modules.
 *
 * Every Shape (including union branches) must also have distinct field names and
 * distinct method names. Module-level name rules reuse l3::module::checkSystem after
 * erasure; class/Shape agreement is checked by type checking.
 *
 * Errors are thrown as exceptions (no AST annotations).
 */
#if !defined(L3_MIXED_VALIDITY_H)
#define L3_MIXED_VALIDITY_H

#include <stdexcept>
#include <string>

#include "mixed/include/ast/MixedSystem.h"

namespace l3::mixed {

/* Violates mixed import structure constraints; CLI prints "bad import". */
class BadImportError : public std::runtime_error {
public:
  explicit BadImportError(const std::string& message) : std::runtime_error(message) {}
};

/* Precondition: system parsed. Throws BadImportError or l3::classy::DuplicateNameError. */
void checkMixedValidity(const MixedSystem& system);

}

#endif
