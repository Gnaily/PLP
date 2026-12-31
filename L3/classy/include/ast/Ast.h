/**
 * Classy AST: one class per production, one header per class.
 *
 *   Program     ::= (Class* Declaration* Statement* Expression)
 *   Class       ::= (class ClassName (FieldName*) Method*)
 *   Method      ::= (method MethodName (Parameter*)
 *                            Declaration* Statement* Expression)
 *   Declaration ::= (def Variable Expression)
 *   Statement   ::= (Variable = Expression)
 *                 | (if0 Expression Block Block)
 *                 | (while0 Expression Block)
 *                 | (Variable --> FieldName = Expression)
 *   Block       ::= Statement
 *                 | (block Declaration* Statement+)
 *   Expression  ::= GoodNumber | Variable
 *                 | (Variable + Variable) | (Variable / Variable)
 *                 | (Variable == Variable)
 *                 | (new ClassName (Variable*))
 *                 | (Variable --> FieldName)
 *                 | (Variable --> MethodName (Variable*))
 *                 | (Variable isa ClassName)
 *
 * Object operations take Variables (except `new`/call arguments), so they are atomic
 * machine steps. `this` is an implicit ordinary variable in method scope and can be
 * shadowed by `(def this ...)`.
 *
 * Index only: nodes live in their own headers (AstNode.h defines NodeKind/NodePtr;
 * Expr, Stmt and Block are abstract intermediate layers). Data only: traversal,
 * printing and checking live elsewhere.
 */
#if !defined(L3_CLASSY_AST_H)
#define L3_CLASSY_AST_H

#include "classy/include/ast/Assign.h"
#include "classy/include/ast/AstNode.h"
#include "classy/include/ast/BinOp.h"
#include "classy/include/ast/Block.h"
#include "classy/include/ast/BlockSeq.h"
#include "classy/include/ast/Class.h"
#include "classy/include/ast/Declaration.h"
#include "classy/include/ast/Expr.h"
#include "classy/include/ast/FieldGet.h"
#include "classy/include/ast/FieldSet.h"
#include "classy/include/ast/If.h"
#include "classy/include/ast/Isa.h"
#include "classy/include/ast/Method.h"
#include "classy/include/ast/MethodCall.h"
#include "classy/include/ast/New.h"
#include "classy/include/ast/Num.h"
#include "classy/include/ast/Program.h"
#include "classy/include/ast/SingleBlock.h"
#include "classy/include/ast/Stmt.h"
#include "classy/include/ast/Var.h"
#include "classy/include/ast/While.h"

#endif
