/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Error node for source that does not satisfy an expected production.
 * source is the offending S-expression rendered as text; message describes the expectation.
 *
 * The validity checker also uses Error for undeclared variable references; in that case
 * text() is the variable name.
 */
#if !defined(L2_AST_ERROR_H)
#define L2_AST_ERROR_H

#include <string>

#include "ast/AstNode.h"

namespace l2 {

class Error : public AstNode {
public:
  Error(std::string source, std::string message)
      : source(std::move(source)), message(std::move(message)) {}

  NodeKind kind() const override { return ERROR; }

  const std::string& text() const { return source; }
  const std::string& reason() const { return message; }

private:
  std::string source;
  std::string message;
};

}  // namespace l2

#endif
