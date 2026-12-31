#include "classy/include/ast/AstParser.h"

#include <utility>

#include "sexp/include/Parser.h"

namespace l3::classy {

using l3::NAME;
using l3::NUMBER;
using l3::SEQ;
using l3::Name;
using l3::Number;
using l3::Seq;
using l3::SimpleSexpr;
using l3::SyntaxError;

namespace {

const std::string& tokenAt(const Seq& item, size_t index, const std::string& place) {
  if (index >= item.items().size()) {
    throw SyntaxError(place + ": too few arguments");
  }
  const SimpleSexpr& token = *item.items()[index];
  if (token.type() != NAME) {
    throw SyntaxError(place + ": item " + std::to_string(index + 1) + " must be a name");
  }
  return static_cast<const Name&>(token).value();
}

bool isToken(const Seq& item, size_t index, const std::string& text) {
  if (index >= item.items().size()) {
    return false;
  }
  const SimpleSexpr& token = *item.items()[index];
  return token.type() == NAME && static_cast<const Name&>(token).value() == text;
}

}

AstParser::AstParser(const SimpleSexpr& expr) : root(expr) {}

const Seq& AstParser::asSeq(const SimpleSexpr& item, const std::string& place) {
  if (item.type() != SEQ) {
    throw SyntaxError(place + ": expected a parenthesized sequence");
  }
  return static_cast<const Seq&>(item);
}

const std::string& AstParser::asName(const SimpleSexpr& item, const std::string& place) {
  if (item.type() != NAME) {
    throw SyntaxError(place + ": expected a name");
  }
  return static_cast<const Name&>(item).value();
}

std::vector<std::string> AstParser::asNameList(const SimpleSexpr& item, const std::string& place) {
  const Seq& seq = asSeq(item, place);
  std::vector<std::string> names;
  names.reserve(seq.items().size());
  for (const auto& each : seq.items()) {
    names.push_back(asName(*each, place));
  }
  return names;
}

const std::string& AstParser::headOf(const Seq& item, const std::string& place) {
  if (item.items().empty()) {
    throw SyntaxError(place + ": empty sequence");
  }
  return asName(*item.items().front(), place);
}

bool AstParser::isClassItem(const SimpleSexpr& item) {
  return item.type() == SEQ && isToken(static_cast<const Seq&>(item), 0, "class");
}

bool AstParser::isDeclarationForm(const SimpleSexpr& item) {
  return item.type() == SEQ && isToken(static_cast<const Seq&>(item), 0, "def");
}

bool AstParser::isStatementForm(const SimpleSexpr& item) {
  if (item.type() != SEQ) {
    return false;
  }
  const Seq& seq = static_cast<const Seq&>(item);
  const size_t size = seq.items().size();
  if (size == 0) {
    return false;
  }
  if (isToken(seq, 0, "if0") || isToken(seq, 0, "while0")) {
    return true;
  }
  if (isToken(seq, 1, "=")) {                                  // (x = e)
      return true;
  }
  if (size == 5 && isToken(seq, 1, "-->") && isToken(seq, 3, "=")) {  // (o --> f = e)
      return true;
  }
  return false;
}

void AstParser::parseSequence(const std::vector<std::unique_ptr<SimpleSexpr>>& items, size_t& index,
                              std::vector<NodePtr>& declarations, std::vector<NodePtr>& statements,
                              NodePtr& expression, bool expectExpression, const std::string& place) {
  while (index < items.size() && isDeclarationForm(*items[index])) {
    declarations.push_back(parseDeclaration(asSeq(*items[index], place + " declaration")));
    ++index;
  }
  while (index < items.size() && isStatementForm(*items[index])) {
    statements.push_back(parseStatement(asSeq(*items[index], place + " statement")));
    ++index;
  }
  if (expectExpression) {
    if (index >= items.size()) {
      throw SyntaxError(place + ": missing trailing expression");
    }
    expression = parseExpression(*items[index]);
    ++index;
  }
  if (index != items.size()) {
    throw SyntaxError(place + ": item " + std::to_string(index + 1) +
                      " is neither a declaration nor a statement (declarations must precede statements; an expression may only appear last)");
  }
}

NodePtr AstParser::parseDeclaration(const Seq& item) {
  const std::string place = "def";
  if (item.items().size() != 3) {
    throw SyntaxError(place + ": expected (def Variable Expression)");
  }
  const std::string& name = tokenAt(item, 1, place);
  return std::make_unique<Declaration>(name, parseExpression(*item.items()[2]));
}

NodePtr AstParser::parseStatement(const Seq& item) {
  if (isToken(item, 0, "if0")) {
    const std::string place = "if0";
    if (item.items().size() != 4) {
      throw SyntaxError(place + ": expected (if0 Expression Block Block)");
    }
    return std::make_unique<If>(parseExpression(*item.items()[1]), parseBlock(*item.items()[2]),
                                parseBlock(*item.items()[3]));
  }
  if (isToken(item, 0, "while0")) {
    const std::string place = "while0";
    if (item.items().size() != 3) {
      throw SyntaxError(place + ": expected (while0 Expression Block)");
    }
    return std::make_unique<While>(parseExpression(*item.items()[1]), parseBlock(*item.items()[2]));
  }
  if (item.items().size() == 5 && isToken(item, 1, "-->") && isToken(item, 3, "=")) {
    const std::string place = "field assignment";
    return std::make_unique<FieldSet>(tokenAt(item, 0, place), tokenAt(item, 2, place),
                                      parseExpression(*item.items()[4]));
  }
  if (isToken(item, 1, "=")) {
    const std::string place = "assignment";
    if (item.items().size() != 3) {
      throw SyntaxError(place + ": expected (Variable = Expression)");
    }
    return std::make_unique<Assign>(tokenAt(item, 0, place), parseExpression(*item.items()[2]));
  }
  throw SyntaxError("statement: unrecognized statement form");
}

NodePtr AstParser::parseBlock(const SimpleSexpr& item) {
  const Seq& seq = asSeq(item, "Block");
  if (isToken(seq, 0, "block")) {
    size_t index = 1;
    std::vector<NodePtr> declarations;
    std::vector<NodePtr> statements;
    NodePtr none;
    parseSequence(seq.items(), index, declarations, statements, none, false, "block");
    if (statements.empty()) {
      throw SyntaxError("block: at least one statement required");
    }
    return std::make_unique<BlockSeq>(std::move(declarations), std::move(statements));
  }
  return std::make_unique<SingleBlock>(parseStatement(seq));
}

NodePtr AstParser::parseExpression(const SimpleSexpr& item) {
  if (item.type() == NUMBER) {
    return std::make_unique<Num>(static_cast<const Number&>(item).value());
  }
  if (item.type() == NAME) {
    return std::make_unique<Var>(static_cast<const Name&>(item).value());
  }

  const Seq& seq = static_cast<const Seq&>(item);
  const size_t size = seq.items().size();
  if (size == 0) {
    throw SyntaxError("Expression: empty sequence");
  }

  if (isToken(seq, 0, "new")) {
    if (size != 3) {
      throw SyntaxError("new: expected (new ClassName (Variable*))");
    }
    return std::make_unique<New>(tokenAt(seq, 1, "new"), asNameList(*seq.items()[2], "new argument"));
  }
  if (isToken(seq, 1, "-->")) {
    if (size == 3) {
      return std::make_unique<FieldGet>(tokenAt(seq, 0, "field access"), tokenAt(seq, 2, "field access"));
    }
    if (size == 4 && seq.items()[3]->type() == SEQ) {
      return std::make_unique<MethodCall>(tokenAt(seq, 0, "method call"), tokenAt(seq, 2, "method call"),
                                          asNameList(*seq.items()[3], "method call argument"));
    }
    throw SyntaxError("Expression: expected (Variable --> FieldName) or (Variable --> MethodName (Variable*))");
  }
  if (isToken(seq, 1, "isa")) {
    if (size != 3) {
      throw SyntaxError("isa: expected (Variable isa ClassName)");
    }
    return std::make_unique<Isa>(tokenAt(seq, 0, "isa"), tokenAt(seq, 2, "isa"));
  }
  if (size == 3) {
    const std::string& op = tokenAt(seq, 1, "binary operation");
    BinOpKind kind;
    if (op == "+") {
      kind = BinOpKind::ADD;
    } else if (op == "/") {
      kind = BinOpKind::DIV;
    } else if (op == "==") {
      kind = BinOpKind::EQ;
    } else {
      throw SyntaxError("Expression: unknown operator " + op);
    }
    return std::make_unique<BinOp>(kind, tokenAt(seq, 0, "binary operation"), tokenAt(seq, 2, "binary operation"));
  }
  throw SyntaxError("Expression: unrecognized expression form");
}

NodePtr AstParser::parseMethod(const Seq& item) {
  const std::string place = "method";
  if (item.items().size() < 3) {
    throw SyntaxError(place + ": expected (method MethodName (Parameter*) body)");
  }
  const std::string& name = tokenAt(item, 1, place);
  std::vector<std::string> parameters = asNameList(*item.items()[2], place + " parameter list");

  size_t index = 3;
  std::vector<NodePtr> declarations;
  std::vector<NodePtr> statements;
  NodePtr expression;
  parseSequence(item.items(), index, declarations, statements, expression, true, place);
  return std::make_unique<Method>(name, std::move(parameters), std::move(declarations),
                                  std::move(statements), std::move(expression));
}

NodePtr AstParser::parseClass(const Seq& item) {
  const std::string place = "class";
  if (item.items().size() < 3) {
    throw SyntaxError(place + ": expected (class ClassName (FieldName*) Method*)");
  }
  const std::string& name = tokenAt(item, 1, place);
  std::vector<std::string> fields = asNameList(*item.items()[2], place + " field list");

  std::vector<NodePtr> methods;
  for (size_t i = 3; i < item.items().size(); ++i) {
    const Seq& method = asSeq(*item.items()[i], place + " method definition");
    if (!isToken(method, 0, "method")) {
      throw SyntaxError(place + ": method definition must start with method");
    }
    methods.push_back(parseMethod(method));
  }
  return std::make_unique<Class>(name, std::move(fields), std::move(methods));
}

NodePtr AstParser::parseProgram() {
  const Seq& items = asSeq(root, "Program");
  size_t index = 0;

  std::vector<NodePtr> classes;
  using Items = std::vector<std::unique_ptr<SimpleSexpr>>;
  const Items& list = items.items();

  while (index < list.size() && isClassItem(*list[index])) {
    classes.push_back(parseClass(asSeq(*list[index], "class definition")));
    ++index;
  }

  std::vector<NodePtr> declarations;
  std::vector<NodePtr> statements;
  NodePtr expression;
  parseSequence(list, index, declarations, statements, expression, true, "Program");
  return std::make_unique<Program>(std::move(classes), std::move(declarations), std::move(statements),
      std::move(expression));
}

}
