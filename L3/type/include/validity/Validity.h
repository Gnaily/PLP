/**
 * Shape validity checks:
 * 1. field names within a Shape are distinct;
 * 2. method names within a Shape are distinct.
 *
 * Module-level rules (unique module names, imports resolving, class duplicates, closed
 * classes) reuse l3::module::checkSystem after erasure; types add only the two shape
 * constraints. Field-order agreement between class and Shape is checked by type
 * checking and reported as type error.
 *
 * Errors are thrown as exceptions (no AST annotations).
 */
#if !defined(L3_TYPE_VALIDITY_H)
#define L3_TYPE_VALIDITY_H

#include "type/include/ast/TypedSystem.h"

namespace l3::type {

/* Precondition: system parsed. Throws l3::classy::DuplicateNameError on duplicate field/method names. */
void checkShapes(const TypedSystem& system);

}

#endif
