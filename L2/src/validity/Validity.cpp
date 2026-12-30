/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "validity/Validity.h"

#include <set>
#include <stdexcept>
#include <utility>

#include "ast/Block.h"
#include "ast/Declaration.h"
#include "ast/Error.h"
#include "ast/Expr.h"
#include "ast/Stmt.h"

namespace l2 {
namespace {

[[noreturn]] void badNode(const std::string& place) {
  throw std::logic_error(place + " contains an Error node; validity check expects a parsed AST");
}

NodePtr undeclared(std::string name) {
  return std::make_unique<Error>(name, "undeclared variable: " + name);
}

NodePtr closedExpression(const NodePtr& node, const std::set<std::string>& declared);

/* Variable slot: clone when declared, otherwise replace with Error. */
NodePtr closedSlot(const NodePtr& node, const std::set<std::string>& declared,
                   const std::string& place) {
  if (node == nullptr) {
    throw std::logic_error(place + " is an empty slot");
  }
  if (node->kind() == ERROR) {
    badNode(place);
  }
  if (node->kind() != VAR) {
    throw std::logic_error(place + " is not a Variable");
  }

  const std::string& name = static_cast<const Var&>(*node).value();
  if (declared.find(name) == declared.end()) {
    return undeclared(name);
  }
  return std::make_unique<Var>(name);
}

NodePtr closedBlock(const NodePtr& node, const std::set<std::string>& declared);

NodePtr closedStatement(const NodePtr& node, const std::set<std::string>& declared) {
  if (node == nullptr) {
    throw std::logic_error("statement slot is empty");
  }
  switch (node->kind()) {
    case ASSIGN: {
      const auto& assign = static_cast<const Assign&>(*node);
      // Check assignment target as well.
      NodePtr target = closedSlot(assign.target(), declared, "assignment target");
      NodePtr rhs = closedExpression(assign.expression(), declared);
      return std::make_unique<Assign>(std::move(target), std::move(rhs));
    }
    case IF: {
      const auto& ifStatement = static_cast<const If&>(*node);
      NodePtr test = closedExpression(ifStatement.condition(), declared);
      NodePtr thenBlock = closedBlock(ifStatement.consequent(), declared);
      NodePtr elseBlock = closedBlock(ifStatement.alternative(), declared);
      return std::make_unique<If>(std::move(test), std::move(thenBlock), std::move(elseBlock));
    }
    case WHILE: {
      const auto& whileStatement = static_cast<const While&>(*node);
      NodePtr test = closedExpression(whileStatement.condition(), declared);
      NodePtr body = closedBlock(whileStatement.loopBody(), declared);
      return std::make_unique<While>(std::move(test), std::move(body));
    }
    case ERROR:
      badNode("Statement");
    default:
      throw std::logic_error("unexpected statement kind");
  }
}

/* Declarations inside a block are local: check against a copied environment. */
std::vector<NodePtr> closedDeclarations(const std::vector<NodePtr>& decls,
                                        std::set<std::string>& declared) {
  std::vector<NodePtr> checked;
  checked.reserve(decls.size());
  for (const auto& node : decls) {
    if (node == nullptr) {
      throw std::logic_error("declaration slot is empty");
    }
    if (node->kind() == ERROR) {
      badNode("Declaration");
    }
    if (node->kind() != DECL) {
      throw std::logic_error("unexpected declaration kind");
    }

    const auto& decl = static_cast<const Declaration&>(*node);
    // Check initializer before adding the name: no self or forward visibility.
    NodePtr rhs = closedExpression(decl.expression(), declared);
    declared.insert(decl.variable());
    checked.push_back(std::make_unique<Declaration>(decl.variable(), std::move(rhs)));
  }
  return checked;
}

NodePtr closedBlock(const NodePtr& node, const std::set<std::string>& declared) {
  if (node == nullptr) {
    throw std::logic_error("block slot is empty");
  }
  switch (node->kind()) {
    case SINGLE_BLOCK: {
      const auto& single = static_cast<const SingleBlock&>(*node);
      return std::make_unique<SingleBlock>(closedStatement(single.statement(), declared));
    }
    case BLOCK_SEQ: {
      const auto& seq = static_cast<const BlockSeq&>(*node);
      std::set<std::string> inner = declared;
      std::vector<NodePtr> decls = closedDeclarations(seq.declarations(), inner);
      std::vector<NodePtr> stmts;
      stmts.reserve(seq.statements().size());
      for (const auto& statement : seq.statements()) {
        stmts.push_back(closedStatement(statement, inner));
      }
      return std::make_unique<BlockSeq>(std::move(decls), std::move(stmts));
    }
    case ERROR:
      badNode("Block");
    default:
      throw std::logic_error("unexpected block kind");
  }
}

NodePtr closedExpression(const NodePtr& node, const std::set<std::string>& declared) {
  if (node == nullptr) {
    throw std::logic_error("expression slot is empty");
  }
  switch (node->kind()) {
    case NUM:
      return std::make_unique<Num>(static_cast<const Num&>(*node).value());
    case VAR: {
      const std::string& name = static_cast<const Var&>(*node).value();
      if (declared.find(name) == declared.end()) {
        return undeclared(name);
      }
      return std::make_unique<Var>(name);
    }
    case BIN_OP: {
      const auto& binOp = static_cast<const BinOp&>(*node);
      NodePtr left = closedSlot(binOp.leftOperand(), declared, "left operand");
      NodePtr right = closedSlot(binOp.rightOperand(), declared, "right operand");
      return std::make_unique<BinOp>(binOp.operation(), std::move(left), std::move(right));
    }
    case ERROR:
      badNode("Expression");
    default:
      throw std::logic_error("unexpected expression kind");
  }
}

void collectNames(const NodePtr& node, std::vector<std::string>& names);
void collectBlock(const NodePtr& node, std::vector<std::string>& names);
void collectStatement(const NodePtr& node, std::vector<std::string>& names);

void collectExpression(const NodePtr& node, std::vector<std::string>& names) {
  if (node->kind() == ERROR) {
    const std::string& name = static_cast<const Error&>(*node).text();
    for (const std::string& known : names) {
      if (known == name) {
        return;
      }
    }
    names.push_back(name);
  } else if (node->kind() == BIN_OP) {
    const auto& binOp = static_cast<const BinOp&>(*node);
    collectExpression(binOp.leftOperand(), names);
    collectExpression(binOp.rightOperand(), names);
  }
}

void collectStatement(const NodePtr& node, std::vector<std::string>& names) {
  switch (node->kind()) {
    case ASSIGN: {
      const auto& assign = static_cast<const Assign&>(*node);
      collectExpression(assign.target(), names);
      collectExpression(assign.expression(), names);
      return;
    }
    case IF: {
      const auto& ifStatement = static_cast<const If&>(*node);
      collectExpression(ifStatement.condition(), names);
      collectBlock(ifStatement.consequent(), names);
      collectBlock(ifStatement.alternative(), names);
      return;
    }
    case WHILE: {
      const auto& whileStatement = static_cast<const While&>(*node);
      collectExpression(whileStatement.condition(), names);
      collectBlock(whileStatement.loopBody(), names);
      return;
    }
    default:
      return;
  }
}

void collectBlock(const NodePtr& node, std::vector<std::string>& names) {
  switch (node->kind()) {
    case SINGLE_BLOCK:
      collectStatement(static_cast<const SingleBlock&>(*node).statement(), names);
      return;
    case BLOCK_SEQ: {
      const auto& seq = static_cast<const BlockSeq&>(*node);
      for (const auto& decl : seq.declarations()) collectNames(decl, names);
      for (const auto& statement : seq.statements()) collectStatement(statement, names);
      return;
    }
    default:
      return;
  }
}

void collectNames(const NodePtr& node, std::vector<std::string>& names) {
  if (node->kind() == DECL) {
    collectExpression(static_cast<const Declaration&>(*node).expression(), names);
  }
}

}  // namespace

Program closedProgram(const Program& program) {
  std::set<std::string> declared;

  std::vector<NodePtr> decls = closedDeclarations(program.declarations(), declared);

  std::vector<NodePtr> stmts;
  stmts.reserve(program.statements().size());
  for (const auto& statement : program.statements()) {
    stmts.push_back(closedStatement(statement, declared));
  }

  NodePtr expr = closedExpression(program.expression(), declared);
  return Program(std::move(decls), std::move(stmts), std::move(expr));
}

std::vector<std::string> undeclaredNames(const Program& program) {
  std::vector<std::string> names;
  for (const auto& decl : program.declarations()) collectNames(decl, names);
  for (const auto& statement : program.statements()) collectStatement(statement, names);
  collectExpression(program.expression(), names);
  return names;
}

}  // namespace l2
