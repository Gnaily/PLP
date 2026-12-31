#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "classy/include/ast/AstParser.h"
#include "classy/include/semantics/Machine.h"
#include "mixed/include/ast/AstParser.h"
#include "mixed/include/ast/MixedSystem.h"
#include "mixed/include/semantics/Erase.h"
#include "mixed/include/semantics/Proxy.h"
#include "mixed/include/semantics/ProxyMachine.h"
#include "mixed/include/semantics/SoundLink.h"
#include "module/include/semantics/Linker.h"
#include "sexp/include/Parser.h"

namespace {

int failures = 0;

void check(bool condition, const std::string& what) {
  if (condition) {
    return;
  }
  ++failures;
  std::cout << "FAIL: " << what << "\n";
}

std::string readFile(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("cannot read " + path);
  }
  std::ostringstream text;
  text << in.rdbuf();
  return text.str();
}

// Test programs live in mixed/tests/ as .ss files (shared with in/out pairs).
std::unique_ptr<l3::mixed::MixedSystem> parseFile(const std::string& name) {
  const std::string source = readFile(std::string(MIXED_DATA_DIR) + "/mixed/tests/" + name);
  l3::Parser sparser(source);
  const std::unique_ptr<l3::SimpleSexpr> sexp = sparser.parse();
  l3::mixed::AstParser parser(*sexp);
  return std::make_unique<l3::mixed::MixedSystem>(parser.parseSystem());
}

l3::classy::ObjectRef plainObject() {
  return std::make_shared<l3::classy::Object>("O", std::vector<std::string>{});
}

std::shared_ptr<const l3::mixed::Shape> shapeOf(const std::string& field) {
  return std::make_shared<const l3::mixed::Shape>(
      std::vector<l3::mixed::FieldType>{l3::mixed::FieldType{field, l3::mixed::Type{}}},
      std::vector<l3::mixed::MethodType>{});
}

// conform

void testConform() {
  using namespace l3::mixed;

  const Type real;
  const std::shared_ptr<const Shape> x = shapeOf("x");
  const std::shared_ptr<const Shape> y = shapeOf("y");
  const Value number{1.0};
  const Value object{plainObject()};
  const Value marked{std::make_shared<const Proxy>(plainObject(), x)};

  check(conform(number, real).has_value(), "number conforms to REAL");
  check(!conform(object, real).has_value(), "object does not conform to REAL");
  check(!conform(number, Type{x}).has_value(), "number does not conform to Shape");

  const auto wrapped = conform(object, Type{x});
  check(wrapped.has_value() && isProxy(*wrapped), "object + Shape wraps into a proxy");
  check(conform(marked, Type{x}).has_value(), "proxy + same Shape passes");
  check(!conform(marked, Type{y}).has_value(), "proxy + different Shape fails");

  const Type either{Type{x}, Type{y}};
  check(conform(marked, either).has_value(), "proxy + union passes when it matches a branch");
  check(!conform(number, either).has_value(), "number + union does not guess a branch");
  check(!conform(object, either).has_value(), "object + union does not guess a branch");
}

// instanceOf

void testInstanceOf() {
  using namespace l3::mixed;
  const l3::classy::ObjectRef object = plainObject();
  const Value plain{object};
  const Value marked{std::make_shared<const Proxy>(object, shapeOf("x"))};

  check(instanceOf(plain, "O"), "plain object is an instance of O");
  check(instanceOf(marked, "O"), "proxy unwraps: wrapped object is an instance of O");
  check(!instanceOf(marked, "P"), "wrapped object is not P");
  check(!instanceOf(Value{1.0}, "O"), "number is not an instance of any class");
}

// soundLink

void testSynthesis() {
  const auto system = parseFile("sound-1-in.ss");
  const l3::mixed::SoundProgram linked = l3::mixed::soundLink(*system);

  const auto& types = linked.classTypes();
  check(types.count("Counter.into.Display.C") == 1, "Display timport synthesizes Counter.into.Display");
  check(types.count("Counter.into.Body.C") == 1, "body timport synthesizes Counter.into.Body");
  check(types.count("Display.D") == 1, "typed module class is also typed");
  check(types.count("Counter.C") == 0, "untyped module class is not typed");

  std::size_t copies = 0;
  for (const auto& each : linked.linkedProgram().classDefinitions()) {
    const auto& definition = static_cast<const l3::classy::Class&>(*each);
    if (definition.className() == "Counter.into.Display.C" ||
        definition.className() == "Counter.into.Body.C") {
      ++copies;
    }
  }
  check(copies == 2, "one untyped class is synthesized into two distinct classes");
}

// Continuation cost of proxy type frames: not visible through in/out output.

void testContinuationCost() {
  const auto system = parseFile("sound-chain-typed.ss");

  const l3::classy::Program erased = l3::module::link(l3::mixed::eraseTypes(*system));
  l3::classy::Machine plain(erased);
  const auto plainOutcome = plain.run();
  check(std::holds_alternative<l3::classy::Value>(plainOutcome), "erasure semantics completes");

  const l3::mixed::SoundProgram linked = l3::mixed::soundLink(*system);
  l3::mixed::Machine machine(linked);
  const auto soundOutcome = machine.run();
  check(std::holds_alternative<l3::mixed::Value>(soundOutcome), "proxy semantics completes");

  /* `this` is bound to the object, so (this --> c) and inner calls avoid proxies; only the outer (a --> ga ()) hits a proxy, adding one type frame to K. Each cross-boundary proxy call adds one frame. */
  check(machine.deepestK() == plain.deepestK() + 1,
        "cross-boundary call uses one more K frame: proxy " + std::to_string(machine.deepestK()) + ", erasure " +
            std::to_string(plain.deepestK()));
}

}

int main() {
  testConform();
  testInstanceOf();
  testSynthesis();
  testContinuationCost();

  if (failures != 0) {
    std::cout << failures << " checks failed\n";
    return 1;
  }
  std::cout << "all passed\n";
  return 0;
}
