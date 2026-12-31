#include "module/include/semantics/ExportMap.h"

#include <stdexcept>

namespace l3::module {

const std::string& ExportMap::classNameOf(const std::string& moduleName) const {
  const auto found = table.find(moduleName);
  if (found == table.end()) {
    throw std::out_of_range("no module in export map: " + moduleName);
  }
  return found->second;
}

ExportMap buildExportMap(const std::vector<Module>& modules) {
  return buildExportMap(modules, modules.size());
}

ExportMap buildExportMap(const std::vector<Module>& modules, std::size_t count) {
  if (count > modules.size()) {
    throw std::out_of_range("export map: requested prefix longer than module list");
  }

  std::map<std::string, std::string> table;
  for (std::size_t index = 0; index < count; ++index) {
    const Module& module = modules[index];
    table.insert({module.moduleName(), module.classDefinition().className()});
  }
  return ExportMap(std::move(table));
}

}
