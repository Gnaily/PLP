/* Unit tests for export map construction and lookup. Duplicate module names are validity checks and tested elsewhere. */
#include <iostream>
#include <stdexcept>
#include <string>

#include "classy/include/ast/AstParser.h"
#include "module/include/ast/AstParser.h"
#include "module/include/semantics/ExportMap.h"
#include "sexp/include/Parser.h"

namespace {

void expect(bool condition, const std::string& what) {
  if (!condition) {
    throw std::runtime_error("failed: " + what);
  }
}

l3::module::ModuleSystem parse(const std::string& source) {
  l3::Parser sparser(source);
  const std::unique_ptr<l3::SimpleSexpr> sexp = sparser.parse();
  l3::module::AstParser parser(*sexp);
  return parser.parseSystem();
}

const char* kTwoModules =
    "((module M (class C ())) (module K (import M) (class D ())) 1.0)";

void testWholeSequence() {
  const l3::module::ModuleSystem system = parse(kTwoModules);
  const l3::module::ExportMap map = l3::module::buildExportMap(system.modules());

  expect(map.size() == 2, "two modules -> two exports");
  expect(map.contains("M") && map.contains("K"), "both module names in map");
  expect(map.classNameOf("M") == "C", "M exports C");
  expect(map.classNameOf("K") == "D", "K exports D");
}

void testPrefix() {
  const l3::module::ModuleSystem system = parse(kTwoModules);

  const l3::module::ExportMap first = l3::module::buildExportMap(system.modules(), 1);
  expect(first.size() == 1, "prefix 1 -> one export");
  expect(first.contains("M"), "prefix contains M");
  expect(!first.contains("K"), "prefix does not contain K");

  bool threw = false;
  try {
    first.classNameOf("K");
  } catch (const std::out_of_range&) {
    threw = true;
  }
  expect(threw, "lookup of missing module throws out_of_range");

  const l3::module::ExportMap whole = l3::module::buildExportMap(system.modules(), 2);
  expect(whole.size() == 2, "prefix of full length -> two exports");
}

void testEmptyAndOverlongPrefix() {
  const l3::module::ModuleSystem bare = parse("(1.0)");
  expect(l3::module::buildExportMap(bare.modules()).size() == 0, "no modules -> empty map");

  bool threw = false;
  try {
    l3::module::buildExportMap(bare.modules(), 1);
  } catch (const std::out_of_range&) {
    threw = true;
  }
  expect(threw, "prefix longer than sequence throws out_of_range");
}

}

int main() {
  try {
    testWholeSequence();
    testPrefix();
    testEmptyAndOverlongPrefix();
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 1;
  }
  std::cout << "passed 3 groups, failed 0\n";
  return 0;
}
