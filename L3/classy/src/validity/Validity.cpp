#include "classy/include/validity/Validity.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace l3::classy {
namespace {

/* Scope is a set of names; only declaredness matters here, not locations. */
using Scope = std::set<std::string>;

const std::string thisName = "this";

void checkForDuplicates(const std::vector<std::string>& names, const std::string& place) {
  std::set<std::string> seen;
  for (const auto& each : names) {
    if (!seen.insert(each).second) {
      throw DuplicateNameError(place + " contains duplicate " + each);
    }
  }
}

void checkExpression(const AstNode& expr, const Scope& scope, const std::set<std::string>& classes);

void requireDeclared(const std::string& variable, const Scope& scope, const std::string& place) {
  if (scope.find(variable) == scope.end()) {
    throw UndeclaredNameError(place + " references undeclared variable " + variable);
  }
}

void requireClass(const std::string& className, const std::set<std::string>& classes, const std::string& place) {
  if (classes.find(className) == classes.end()) {
    throw UndeclaredNameError(place + " references undefined class " + className);
  }
}

void checkExpression(const AstNode& expr, const Scope& scope, const std::set<std::string>& classes) {
  switch (expr.kind()) {
    case NUM:
      return;

    case VAR:
      requireDeclared(static_cast<const Var&>(expr).value(), scope, "expression");
      return;

    case BIN_OP: {
      const auto& binOp = static_cast<const BinOp&>(expr);
      requireDeclared(binOp.leftOperand(), scope, "binary operation");
      requireDeclared(binOp.rightOperand(), scope, "binary operation");
      return;
    }

    case NEW: {
      const auto& creation = static_cast<const New&>(expr);
      requireClass(creation.classOf(), classes, "new");
      for (const auto& each : creation.arguments()) {
        requireDeclared(each, scope, "new argument");
      }
      return;
    }

    case FIELD_GET: {
      const auto& access = static_cast<const FieldGet&>(expr);
      requireDeclared(access.objectRef(), scope, "field access");
      /* Field existence depends on the target's dynamic type, so it is not checked here. */
      return;
    }

    case METHOD_CALL: {
      const auto& call = static_cast<const MethodCall&>(expr);
      requireDeclared(call.objectRef(), scope, "method call");
      for (const auto& each : call.arguments()) {
        requireDeclared(each, scope, "method call argument");
      }
      return;
    }

    case ISA: {
      const auto& check = static_cast<const Isa&>(expr);
      requireDeclared(check.objectRef(), scope, "isa");
      requireClass(check.classOf(), classes, "isa");
      return;
    }

    default:
      break;
  }
  // Reaching this node kind in expression position indicates a parser bug.
  throw DuplicateNameError("AST contains a non-expression node in expression position");
}

void checkBlock(const Block& block, const Scope& scope, const std::set<std::string>& classes);

void checkStatement(const AstNode& stmt, Scope& scope, const std::set<std::string>& classes) {
  switch (stmt.kind()) {
    case ASSIGN: {
      const auto& assign = static_cast<const Assign&>(stmt);
      checkExpression(*assign.expression(), scope, classes);
      requireDeclared(assign.variable(), scope, "assignment target");
      return;
    }

    /* (def x e) in a block: check e, then add x to this block's scope. */
    case DECLARATION: {
      const auto& declaration = static_cast<const Declaration&>(stmt);
      checkExpression(*declaration.expression(), scope, classes);
      scope.insert(declaration.variable());
      return;
    }

    case IF: {
      const auto& branch = static_cast<const If&>(stmt);
      checkExpression(*branch.condition(), scope, classes);
      checkBlock(static_cast<const Block&>(*branch.consequent()), scope, classes);
      checkBlock(static_cast<const Block&>(*branch.alternative()), scope, classes);
      return;
    }

    case WHILE: {
      const auto& loop = static_cast<const While&>(stmt);
      checkExpression(*loop.condition(), scope, classes);
      checkBlock(static_cast<const Block&>(*loop.loopBody()), scope, classes);
      return;
    }

    case FIELD_SET: {
      const auto& mutation = static_cast<const FieldSet&>(stmt);
      checkExpression(*mutation.expression(), scope, classes);
      requireDeclared(mutation.objectRef(), scope, "field assignment target");
      return;
    }

    default:
      throw DuplicateNameError("AST contains a non-statement node in statement position");
  }
}

/* A block is a scope: copy the scope so block-local definitions stay local. */
void checkBlock(const Block& block, const Scope& scope, const std::set<std::string>& classes) {
  if (block.kind() == SINGLE_BLOCK) {
    Scope inner = scope;
    checkStatement(*static_cast<const SingleBlock&>(block).statement(), inner, classes);
    return;
  }
  Scope inner = scope;
  const auto& seq = static_cast<const BlockSeq&>(block);
  for (const auto& each : seq.declarations()) {
    checkStatement(*each, inner, classes);
  }
  for (const auto& each : seq.statements()) {
    checkStatement(*each, inner, classes);
  }
}

}

void checkValidity(const Program& program) {
  /* Pass 1: class names are unique across the program. */
  std::vector<std::string> classNames;
  for (const auto& each : program.classDefinitions()) {
    classNames.push_back(static_cast<const Class&>(*each).className());
  }
  checkForDuplicates(classNames, "class names");

  const std::set<std::string> classes(classNames.begin(), classNames.end());

  /* Pass 2: within a class, fields, methods and parameters are pairwise distinct. */
  for (const auto& each : program.classDefinitions()) {
    const auto& definition = static_cast<const Class&>(*each);
    checkForDuplicates(definition.fieldNames(), "class " + definition.className() + " field names");

    std::vector<std::string> methodNames;
    for (const auto& method : definition.methodDefinitions()) {
      const auto& candidate = static_cast<const Method&>(*method);
      methodNames.push_back(candidate.methodName());
      checkForDuplicates(candidate.parameters(), "method " + candidate.methodName() + " parameter names");
    }
    checkForDuplicates(methodNames, "class " + definition.className() + " method names");
  }

  /* Pass 3: every name reference resolves. Method scope binds `this` and parameters. */
  for (const auto& each : program.classDefinitions()) {
    const auto& definition = static_cast<const Class&>(*each);
    for (const auto& method : definition.methodDefinitions()) {
      const auto& candidate = static_cast<const Method&>(*method);
      Scope scope;
      scope.insert(thisName);
      for (const auto& parameter : candidate.parameters()) {
        scope.insert(parameter);
      }
      for (const auto& declaration : candidate.declarations()) {
        checkStatement(*declaration, scope, classes);
      }
      for (const auto& stmt : candidate.statements()) {
        checkStatement(*stmt, scope, classes);
      }
      checkExpression(*candidate.expression(), scope, classes);
    }
  }

  Scope scope;
  for (const auto& each : program.declarations()) {
    checkStatement(*each, scope, classes);
  }
  for (const auto& each : program.statements()) {
    checkStatement(*each, scope, classes);
  }
  checkExpression(*program.expression(), scope, classes);
}

}
