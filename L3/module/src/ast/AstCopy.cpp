#include "module/include/ast/AstCopy.h"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace l3::module {
namespace {

const ClassRenamer identity = [](const std::string& name) { return name; };

l3::classy::NodePtr copyBlock(const l3::classy::AstNode& node, const ClassRenamer& rename);

l3::classy::NodePtr copyExpression(const l3::classy::AstNode& node, const ClassRenamer& rename) {
  using namespace l3::classy;
  switch (node.kind()) {
    case NUM: {
      const auto& number = static_cast<const Num&>(node);
      return std::make_unique<Num>(number.value());
    }
    case VAR: {
      const auto& variable = static_cast<const Var&>(node);
      return std::make_unique<Var>(variable.value());
    }
    case BIN_OP: {
      const auto& binOp = static_cast<const BinOp&>(node);
      return std::make_unique<BinOp>(binOp.operation(), binOp.leftOperand(), binOp.rightOperand());
    }
    case NEW: {
      const auto& creation = static_cast<const New&>(node);
      return std::make_unique<New>(rename(creation.classOf()), creation.arguments());
    }
    case FIELD_GET: {
      const auto& access = static_cast<const FieldGet&>(node);
      return std::make_unique<FieldGet>(access.objectRef(), access.fieldName());
    }
    case METHOD_CALL: {
      const auto& call = static_cast<const MethodCall&>(node);
      return std::make_unique<MethodCall>(call.objectRef(), call.methodName(), call.arguments());
    }
    case ISA: {
      const auto& check = static_cast<const Isa&>(node);
      return std::make_unique<Isa>(check.objectRef(), rename(check.classOf()));
    }
    default:
      break;
  }
  throw std::logic_error("copyAst: non-expression node in expression position");
}

l3::classy::NodePtr copyStatement(const l3::classy::AstNode& node, const ClassRenamer& rename) {
  using namespace l3::classy;
  switch (node.kind()) {
    case ASSIGN: {
      const auto& assign = static_cast<const Assign&>(node);
      return std::make_unique<Assign>(assign.variable(),
                                      copyExpression(*assign.expression(), rename));
    }
    case DECLARATION: {
      const auto& declaration = static_cast<const Declaration&>(node);
      return std::make_unique<Declaration>(declaration.variable(),
          copyExpression(*declaration.expression(), rename));
    }
    case IF: {
      const auto& branch = static_cast<const If&>(node);
      return std::make_unique<If>(copyExpression(*branch.condition(), rename),
                                  copyBlock(*branch.consequent(), rename),
                                  copyBlock(*branch.alternative(), rename));
    }
    case WHILE: {
      const auto& loop = static_cast<const While&>(node);
      return std::make_unique<While>(copyExpression(*loop.condition(), rename),
          copyBlock(*loop.loopBody(), rename));
    }
    case FIELD_SET: {
      const auto& mutation = static_cast<const FieldSet&>(node);
      return std::make_unique<FieldSet>(mutation.objectRef(), mutation.fieldName(),
                                        copyExpression(*mutation.expression(), rename));
    }
    default:
      break;
  }
  throw std::logic_error("copyAst: non-statement node in statement position");
}

l3::classy::NodePtr copyBlock(const l3::classy::AstNode& node, const ClassRenamer& rename) {
  using namespace l3::classy;
  if (node.kind() == SINGLE_BLOCK) {
    const auto& single = static_cast<const SingleBlock&>(node);
    return std::make_unique<SingleBlock>(copyStatement(*single.statement(), rename));
  }
  if (node.kind() == BLOCK_SEQ) {
    const auto& sequence = static_cast<const BlockSeq&>(node);
    return std::make_unique<BlockSeq>(copyAsts(sequence.declarations(), rename),
                                      copyAsts(sequence.statements(), rename));
  }
  throw std::logic_error("copyAst: unexpected node in block position");
}

}

std::vector<l3::classy::NodePtr> copyAsts(const std::vector<l3::classy::NodePtr>& nodes,
                                      const ClassRenamer& rename) {
  std::vector<l3::classy::NodePtr> copies;
  copies.reserve(nodes.size());
  for (const auto& each : nodes) {
    copies.push_back(copyAst(*each, rename));
  }
  return copies;
}

std::vector<l3::classy::NodePtr> copyAsts(const std::vector<l3::classy::NodePtr>& nodes) {
  return copyAsts(nodes, identity);
}

l3::classy::NodePtr copyAst(const l3::classy::AstNode& node) { return copyAst(node, identity); }

l3::classy::NodePtr copyAst(const l3::classy::AstNode& node, const ClassRenamer& rename) {
  using namespace l3::classy;
  switch (node.kind()) {
    case METHOD: {
      const auto& method = static_cast<const Method&>(node);
      return std::make_unique<Method>(method.methodName(), method.parameters(),
                                      copyAsts(method.declarations(), rename),
                                      copyAsts(method.statements(), rename),
                                      copyExpression(*method.expression(), rename));
    }
    case CLASS: {
      const auto& definition = static_cast<const Class&>(node);
      return std::make_unique<Class>(rename(definition.className()), definition.fieldNames(),
          copyAsts(definition.methodDefinitions(), rename));
    }
    case PROGRAM: {
      const auto& program = static_cast<const Program&>(node);
      return std::make_unique<Program>(copyAsts(program.classDefinitions(), rename),
          copyAsts(program.declarations(), rename),
          copyAsts(program.statements(), rename),
          copyExpression(*program.expression(), rename));
    }
    case ASSIGN:
    case DECLARATION:
    case IF:
    case WHILE:
    case FIELD_SET:
      return copyStatement(node, rename);
    case SINGLE_BLOCK:
    case BLOCK_SEQ:
      return copyBlock(node, rename);
    default:
      return copyExpression(node, rename);
  }
}

}
