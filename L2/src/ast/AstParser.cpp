/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "ast/AstParser.h"

#include <cstdio>
#include <string_view>
#include <utility>
#include <vector>

#include "ast/Block.h"
#include "ast/Declaration.h"
#include "ast/Error.h"
#include "ast/Expr.h"
#include "ast/Stmt.h"

namespace l2 {
namespace {

const plp::Seq* asSeq(const plp::SimpleSexpr& ss) {
  return ss.type() == plp::SEQ ? static_cast<const plp::Seq*>(&ss) : nullptr;
}

bool isSymbol(const plp::SimpleSexpr& ss, std::string_view text) {
  return ss.type() == plp::NAME && static_cast<const plp::Name&>(ss).value() == text;
}

// Variable is a Name that is not a keyword.
bool isKeyword(std::string_view text) {
  return text == "def" || text == "if0" || text == "while0" || text == "block" || text == "=" ||
         text == "+" || text == "/" || text == "==";
}

const plp::Name* asVariable(const plp::SimpleSexpr& ss) {
  if (ss.type() != plp::NAME) {
    return nullptr;
  }
  const plp::Name& name = static_cast<const plp::Name&>(ss);
  return isKeyword(name.value()) ? nullptr : &name;
}

// GoodNumber is a double in [-1000.0, +1000.0].
bool isGoodNumber(double value) { return value >= -1000.0 && value <= 1000.0; }

// Render an S-expression as text for Error nodes.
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

// Detect a (def ...) form to split declaration and statement sections.
bool startsDeclaration(const plp::SimpleSexpr& ss) {
  const plp::Seq* seq = asSeq(ss);
  return seq != nullptr && !seq->items().empty() && isSymbol(*seq->items()[0], "def");
}

}  // namespace

AstParser::AstParser(std::unique_ptr<plp::SimpleSexpr> ss) : ss(std::move(ss)) {}

std::unique_ptr<Program> AstParser::parse() {
  NodePtr root = program();
  if (root->kind() != PROGRAM) {
    return nullptr;
  }
  return std::unique_ptr<Program>(static_cast<Program*>(root.release()));
}

/* Program ::= ( Declaration* Statement* Expression ) */
NodePtr AstParser::program() {
  const plp::Seq* seq = asSeq(*ss);
  if (seq == nullptr) {
    return fail(*ss, "Program expects a list, e.g. ((def x 1.0) x)");
  }

  const auto& items = seq->items();
  if (items.empty()) {
    return fail(*ss, "Program requires a final Expression");
  }

  // Declarations come first; later (def ...) forms are handled as statements and rejected.
  std::size_t i = 0;
  std::vector<NodePtr> decls;
  while (i + 1 < items.size() && startsDeclaration(*items[i])) {
    decls.push_back(declaration(*static_cast<const plp::Seq*>(items[i].get())));
    ++i;
  }

  std::vector<NodePtr> stmts;
  for (; i + 1 < items.size(); ++i) stmts.push_back(statement(*items[i]));
  NodePtr expr = expression(*items.back());
  return std::make_unique<Program>(std::move(decls), std::move(stmts), std::move(expr));
}

/* Declaration ::= ( def Variable Expression ) */
NodePtr AstParser::declaration(const plp::Seq& seq) {
  const auto& items = seq.items();
  if (items.size() != 3) {
    return fail(seq, "Declaration expects (def Variable Expression)");
  }

  const plp::Name* target = asVariable(*items[1]);
  if (target == nullptr) {
    return fail(*items[1], "def requires a Variable name");
  }
  return std::make_unique<Declaration>(target->value(), expression(*items[2]));
}

/* Statement ::= ( Variable = Expression ) | ( if0 Expression Block Block ) | ( while0 Expression Block ) */
NodePtr AstParser::statement(const plp::SimpleSexpr& ss) {
  const plp::Seq* seq = asSeq(ss);
  if (seq == nullptr) {
    return fail(ss, "Statement expects a list, e.g. (x = 1.0)");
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
  return fail(ss, "Statement expects assignment, (if0 ...), or (while0 ...)");
}

NodePtr AstParser::assignment(const plp::Seq& seq) {
  const auto& items = seq.items();
  NodePtr target = variableSlot(*items[0], "assignment target must be a Variable");
  if (!isSymbol(*items[1], "=")) {
    return fail(*items[1], "assignment expects '='");
  }
  return std::make_unique<Assign>(std::move(target), expression(*items[2]));
}

NodePtr AstParser::ifStatement(const plp::Seq& seq) {
  const auto& items = seq.items();
  return std::make_unique<If>(expression(*items[1]), block(*items[2]), block(*items[3]));
}

NodePtr AstParser::whileStatement(const plp::Seq& seq) {
  const auto& items = seq.items();
  return std::make_unique<While>(expression(*items[1]), block(*items[2]));
}

/* Block ::= Statement | ( block Declaration* Statement+ ) */
NodePtr AstParser::block(const plp::SimpleSexpr& ss) {
  const plp::Seq* seq = asSeq(ss);
  if (seq == nullptr) {
    return fail(ss, "Block expects a Statement or (block ...)");
  }

  const auto& items = seq->items();
  if (items.empty() || !isSymbol(*items[0], "block")) {
    return std::make_unique<SingleBlock>(statement(ss));
  }

  // Declarations come first, then one or more statements.
  std::size_t i = 1;
  std::vector<NodePtr> decls;
  while (i < items.size() && startsDeclaration(*items[i])) {
    decls.push_back(declaration(*static_cast<const plp::Seq*>(items[i].get())));
    ++i;
  }

  std::vector<NodePtr> stmts;
  for (; i < items.size(); ++i) stmts.push_back(statement(*items[i]));
  if (stmts.empty()) {
    return fail(ss, "(block ...) requires at least one Statement");
  }

  return std::make_unique<BlockSeq>(std::move(decls), std::move(stmts));
}

/* Expression ::= GoodNumber | Variable
 *              | ( Variable + Variable ) | ( Variable / Variable ) | ( Variable == Variable ) */
NodePtr AstParser::expression(const plp::SimpleSexpr& ss) {
  if (ss.type() == plp::NUMBER) {
    const double value = static_cast<const plp::Number&>(ss).value();
    if (!isGoodNumber(value)) {
      return fail(ss, "[" + textOf(ss) + "] is not a GoodNumber in [-1000.0, 1000.0]");
    }
    return std::make_unique<Num>(value);
  }
  if (ss.type() == plp::NAME) {
    const plp::Name* name = asVariable(ss);
    if (name == nullptr) {
      return fail(ss, "[" + static_cast<const plp::Name&>(ss).value() + "] is not a valid Variable");
    }
    return std::make_unique<Var>(name->value());
  }

  const plp::Seq* seq = asSeq(ss);
  if (seq == nullptr) {
    return fail(ss, "Expression expects GoodNumber, Variable, or (Variable op Variable)");
  }
  return binaryOp(*seq);
}

NodePtr AstParser::binaryOp(const plp::Seq& seq) {
  const auto& items = seq.items();
  if (items.size() != 3) {
    return fail(seq, "Binary expression expects (Variable + Variable), (Variable / Variable), or (Variable == Variable)");
  }

  NodePtr left = variableSlot(*items[0], "left operand must be a Variable");
  NodePtr right = variableSlot(*items[2], "right operand must be a Variable");

  BinOpKind op;
  if (isSymbol(*items[1], "+")) {
    op = BinOpKind::ADD;
  } else if (isSymbol(*items[1], "/")) {
    op = BinOpKind::DIV;
  } else if (isSymbol(*items[1], "==")) {
    op = BinOpKind::EQ;
  } else {
    return fail(*items[1], "operator must be one of +, /, ==");
  }
  return std::make_unique<BinOp>(op, std::move(left), std::move(right));
}

NodePtr AstParser::variableSlot(const plp::SimpleSexpr& ss, std::string message) {
  const plp::Name* name = asVariable(ss);
  if (name == nullptr) {
    return fail(ss, std::move(message));
  }
  return std::make_unique<Var>(name->value());
}

NodePtr AstParser::fail(const plp::SimpleSexpr& ss, std::string message) {
  if (!failed) {
    failed = true;
    failureMessage = message;
  }
  return std::make_unique<Error>(textOf(ss), std::move(message));
}

}  // namespace l2
