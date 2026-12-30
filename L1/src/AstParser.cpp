/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "ast/AstParser.h"

#include <cmath>
#include <cstdio>
#include <string_view>
#include <utility>
#include <vector>

#include "ast/Block.h"
#include "ast/Error.h"
#include "ast/Expr.h"
#include "ast/Stmt.h"

namespace ast {
namespace {

const plp::Seq* asSeq(const plp::SimpleSexpr& ss) {
  return ss.type() == plp::SEQ ? static_cast<const plp::Seq*>(&ss) : nullptr;
}

bool isSymbol(const plp::SimpleSexpr& ss, std::string_view text) {
  return ss.type() == plp::NAME && static_cast<const plp::Name&>(ss).value() == text;
}

bool isAlphabetical(char ch) { return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'); }

bool isDigit(char ch) { return ch >= '0' && ch <= '9'; }

// Variable: starts with a letter, letters/digits only, at most 10 chars, not if0 or while0.
bool isVariableName(std::string_view text) {
  if (text.empty() || text.size() > 10) {
    return false;
  }
  if (!isAlphabetical(text[0])) {
    return false;
  }
  for (char ch : text) {
    if (!isAlphabetical(ch) && !isDigit(ch)) {
      return false;
    }
  }
  return text != "if0" && text != "while0";
}

const plp::Name* asVariable(const plp::SimpleSexpr& ss) {
  if (ss.type() != plp::NAME) {
    return nullptr;
  }
  const plp::Name& name = static_cast<const plp::Name&>(ss);
  return isVariableName(name.value()) ? &name : nullptr;
}

// Render an S-expression back to text for Error nodes.
std::string textOf(const plp::SimpleSexpr& ss) {
  if (ss.type() == plp::NAME) {
    return static_cast<const plp::Name&>(ss).value();
  }
  if (ss.type() == plp::NUMBER) {
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%g", static_cast<const plp::Number&>(ss).value());
    return buffer;
  }

  std::string out = "(";
  const auto& items = static_cast<const plp::Seq&>(ss).items();
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (i > 0) {
      out += ' ';
    }
    out += textOf(*items[i]);
  }
  return out + ')';
}

}  // namespace

bool hasAtMostOneDecimalDigit(double value) {
  const double scaled = value * 10.0;
  return std::fabs(scaled - std::round(scaled)) < 1e-9;
}

AstParser::AstParser(std::unique_ptr<plp::SimpleSexpr> ss) : ss(std::move(ss)) {}

std::unique_ptr<Program> AstParser::parse() {
  NodePtr root = program();
  if (root->kind() != PROGRAM) {
    return nullptr;
  }
  return std::unique_ptr<Program>(static_cast<Program*>(root.release()));
}

/* Program ::= ( Statement* Expression ) */
NodePtr AstParser::program() {
  const plp::Seq* seq = asSeq(*ss);
  if (seq == nullptr) {
    return fail(*ss, "Program expects (...), e.g. ((x = 1.0) x)");
  }

  const auto& items = seq->items();
  if (items.empty()) {
    return fail(*ss, "Program requires at least one Expression");
  }

  std::vector<NodePtr> stmts;
  for (std::size_t i = 0; i + 1 < items.size(); ++i) stmts.push_back(statement(*items[i]));
  NodePtr expr = expression(*items.back());
  return std::make_unique<Program>(std::move(stmts), std::move(expr));
}

/* Statement ::= ( Variable = Expression ) | ( if0 Expression Block Block ) | ( while0 Expression Block ) */
NodePtr AstParser::statement(const plp::SimpleSexpr& ss) {
  const plp::Seq* seq = asSeq(ss);
  if (seq == nullptr) {
    return fail(ss, "Statement expects (...), e.g. (x = 1.0)");
  }

  const auto& items = seq->items();
  if (items.size() == 4 && isSymbol(*items[0], "if0")) {
    return ifStatement(*seq);
  }
  if (items.size() == 3 && isSymbol(*items[0], "while0")) {
    return whileStatement(*seq);
  }
  if (items.size() == 3) {
    return assignment(*seq);
  }
  return fail(ss, "Statement expects (Variable = Expression), (if0 ...), or (while0 ...)");
}

NodePtr AstParser::assignment(const plp::Seq& seq) {
  const auto& items = seq.items();
  const plp::Name* target = asVariable(*items[0]);
  if (target == nullptr) {
    return fail(*items[0], "assignment left side must be a Variable");
  }
  if (!isSymbol(*items[1], "=")) {
    return fail(*items[1], "assignment is missing '='");
  }
  return std::make_unique<Assign>(target->value(), expression(*items[2]));
}

NodePtr AstParser::ifStatement(const plp::Seq& seq) {
  const auto& items = seq.items();
  return std::make_unique<If>(expression(*items[1]), block(*items[2]), block(*items[3]));
}

NodePtr AstParser::whileStatement(const plp::Seq& seq) {
  const auto& items = seq.items();
  return std::make_unique<While>(expression(*items[1]), block(*items[2]));
}

/* Block ::= Statement | ( block Statement+ ) */
NodePtr AstParser::block(const plp::SimpleSexpr& ss) {
  const plp::Seq* seq = asSeq(ss);
  if (seq == nullptr) {
    return fail(ss, "Block expects a Statement or (block ...)");
  }

  const auto& items = seq->items();
  if (items.empty() || !isSymbol(*items[0], "block")) {
    return std::make_unique<SingleBlock>(statement(ss));
  }
  if (items.size() < 2) {
    return fail(ss, "(block ...) requires at least one Statement");
  }

  std::vector<NodePtr> stmts;
  for (std::size_t i = 1; i < items.size(); ++i) stmts.push_back(statement(*items[i]));
  return std::make_unique<BlockSeq>(std::move(stmts));
}

/* Expression ::= Number | Variable | ( Variable + Variable ) | ( Variable / Variable ) | ( Variable == Variable ) */
NodePtr AstParser::expression(const plp::SimpleSexpr& ss) {
  if (ss.type() == plp::NUMBER) {
    const double value = static_cast<const plp::Number&>(ss).value();
    if (!hasAtMostOneDecimalDigit(value)) {
      return fail(ss, "Number must have at most one decimal digit");
    }
    return std::make_unique<Num>(value);
  }
  if (ss.type() == plp::NAME) {
    const plp::Name* name = asVariable(ss);
    if (name == nullptr) {
      return fail(ss, "[" + static_cast<const plp::Name&>(ss).value() + "] is not a legal Variable");
    }
    return std::make_unique<Var>(name->value());
  }

  const plp::Seq* seq = asSeq(ss);
  if (seq == nullptr) {
    return fail(ss, "Expression expects Number, Variable, or (Variable op Variable)");
  }
  return binaryOp(*seq);
}

NodePtr AstParser::binaryOp(const plp::Seq& seq) {
  const auto& items = seq.items();
  if (items.size() != 3) {
    return fail(seq, "Expression expects (Variable + Variable), (Variable / Variable), or (Variable == Variable)");
  }

  const plp::Name* left = asVariable(*items[0]);
  if (left == nullptr) {
    return fail(*items[0], "left operand must be a Variable");
  }
  const plp::Name* right = asVariable(*items[2]);
  if (right == nullptr) {
    return fail(*items[2], "right operand must be a Variable");
  }

  BinOpKind op;
  if (isSymbol(*items[1], "+")) {
    op = BinOpKind::ADD;
  } else if (isSymbol(*items[1], "/")) {
    op = BinOpKind::DIV;
  } else if (isSymbol(*items[1], "==")) {
    op = BinOpKind::EQ;
  } else {
    return fail(*items[1], "operator must be +, /, or ==");
  }
  return std::make_unique<BinOp>(op, left->value(), right->value());
}

NodePtr AstParser::fail(const plp::SimpleSexpr& ss, std::string message) {
  if (!failed) {
    failed = true;
    failureMessage = message;
  }
  return std::make_unique<Error>(textOf(ss), std::move(message));
}

}  // namespace ast
