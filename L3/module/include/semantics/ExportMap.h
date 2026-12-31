/**
 * ExportMap: module interface table (ModuleName -> ClassName).
 *
 * A module exports its single class name, so the interface is a name-to-name map.
 * std::map keeps iteration and lookup deterministic.
 *
 * Precondition: module names are distinct; duplicates are reported by validity checks.
 */
#if !defined(L3_MODULE_EXPORT_MAP_H)
#define L3_MODULE_EXPORT_MAP_H

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "module/include/ast/Module.h"

namespace l3::module {

/* Lookup only; no validation. */
class ExportMap {
public:
  ExportMap() = default;
  explicit ExportMap(std::map<std::string, std::string> table) : table(std::move(table)) {}

  bool contains(const std::string& moduleName) const { return table.count(moduleName) != 0; }

  /* Precondition: moduleName exists in the table; throws std::out_of_range otherwise. */
  const std::string& classNameOf(const std::string& moduleName) const;

  std::size_t size() const { return table.size(); }

private:
  std::map<std::string, std::string> table;
};

/* Export map for the whole module list. */
ExportMap buildExportMap(const std::vector<Module>& modules);

/* Export map for the first count modules (prefix); avoids copying Modules, which own unique_ptr. */
ExportMap buildExportMap(const std::vector<Module>& modules, std::size_t count);

}

#endif
