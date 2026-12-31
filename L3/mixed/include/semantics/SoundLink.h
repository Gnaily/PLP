/**
 * soundLink: turns a well-formed, valid, type-checked Mixed system into a Classy
 * program plus a typed-class table.
 *
 * Three passes:
 * 1. Synthesis: each (timport M S) creates a copy of M as a typed module named by
 *    position (M.into.K for an import in module K, M.into.Body for a body import),
 *    and rewrites the timport to (import M.into.K). The same untyped module viewed
 *    through two Shapes becomes two distinct classes.
 * 2. Typed classes: record each tmodule's Shape for its fully qualified class name.
 * 3. Link with the Module linker: rename classes to Module.Class and strip shells.
 *
 * Because l3::classy::Class has no type slot and the proxy machine needs the type at
 * instance creation, SoundProgram carries a class name -> Shape table instead of
 * adding a field to Classy's AST.
 *
 * Precondition: valid input; synthesized names M.into.K / M.into.Body do not collide
 * (no module named Body and no existing X.into.Y); throws std::runtime_error on collision.
 */
#if !defined(L3_MIXED_SOUND_LINK_H)
#define L3_MIXED_SOUND_LINK_H

#include <map>
#include <memory>
#include <string>
#include <utility>

#include "classy/include/ast/Ast.h"
#include "mixed/include/ast/MixedSystem.h"
#include "mixed/include/ast/Type.h"

namespace l3::mixed {

/* Linked Classy program plus its typed-class table. */
class SoundProgram {
public:
  SoundProgram(l3::classy::Program linked,
      std::map<std::string, std::shared_ptr<const Shape>> classTypes)
      : program(std::move(linked)), types(std::move(classTypes)) {}

  const l3::classy::Program& linkedProgram() const { return program; }

  /* Returns null for classes from untyped modules. */
  std::shared_ptr<const Shape> typeOfClass(const std::string& qualifiedClassName) const;

  const std::map<std::string, std::shared_ptr<const Shape>>& classTypes() const { return types; }

private:
  l3::classy::Program program;
  std::map<std::string, std::shared_ptr<const Shape>> types;
};

/* Precondition: system is well-formed, valid and type-checked. Throws std::runtime_error on naming collision. */
SoundProgram soundLink(const MixedSystem& system);

}

#endif
