/**
 * Import: (import ModuleName)
 *
 * Brings ModuleName's exported class name into the enclosing lexical region (module
 * or system body). Since a module exports its sole class name, Import stores only the
 * module name; class resolution belongs to the export map.
 *
 * Data only.
 */
#if !defined(L3_MODULE_IMPORT_H)
#define L3_MODULE_IMPORT_H

#include <string>
#include <utility>

namespace l3::module {

class Import {
public:
  explicit Import(std::string moduleName) : name(std::move(moduleName)) {}

  const std::string& moduleName() const { return name; }

private:
  std::string name;
};

}

#endif
