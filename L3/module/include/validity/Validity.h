/**
 * Module validity checks:
 * 1. each module's class is closed (class names point to local or imported classes,
 *    and every variable reference resolves);
 * 2. each import refers to an earlier module.
 *
 * Errors are thrown as exceptions (no AST annotations). Class-internal checks reuse
 * l3::classy::checkValidity by wrapping the module class with empty stub classes for
 * each visible imported class.
 *
 * Precondition: module parsed; earlier is the export map of preceding modules.
 */
#if !defined(L3_MODULE_VALIDITY_H)
#define L3_MODULE_VALIDITY_H

#include <stdexcept>
#include <string>

#include "module/include/ast/Module.h"
#include "module/include/ast/ModuleSystem.h"
#include "module/include/semantics/ExportMap.h"

namespace l3::module {

/* Duplicate module name in the system; CLI prints "duplicate module name". */
class DuplicateModuleError : public std::runtime_error {
public:
  explicit DuplicateModuleError(const std::string& message) : std::runtime_error(message) {}
};

/* Import refers to a missing module; CLI prints "import of non-existing module". */
class ImportError : public std::runtime_error {
public:
  explicit ImportError(const std::string& message) : std::runtime_error(message) {}
};

/* Other errors reuse l3::classy::DuplicateNameError and UndeclaredNameError. */

/* Check one module; earlier is the export map of preceding modules. */
void checkModule(const Module& module, const ExportMap& earlier);

/* Check the system body; exported is the export map for the whole system. */
void checkBody(const ModuleSystem& system, const ExportMap& exported);

/* Check the whole system: duplicate module names, then each module, then body. */
void checkSystem(const ModuleSystem& system);

}

#endif
