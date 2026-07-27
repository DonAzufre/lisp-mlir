#pragma once

#include <Scheme/AST/ASTNodes.h>
#include <llvm/ADT/ArrayRef.h>
#include <llvm/Support/raw_ostream.h>

namespace scheme::ast {

class ASTPrinter {
  llvm::raw_ostream &os;
  int indentLevel = 0;

  void printIndent();

  // Per-node-type printers — called from printNode's visitor dispatch

  void printLiteral(LiteralExpr const &lit);
  void printVariable(VariableExpr const &var);
  void printQuote(QuoteExpr const &q);
  void printLambda(LambdaExpr const &lam);
  void printIf(IfExpr const &ifExpr);
  void printBegin(BeginExpr const &begin);
  void printSet(SetExpr const &set);
  void printDefine(DefineExpr const &def);
  void printCall(CallExpr const &call);
  void printVector(VectorExpr const &vec);

public:
  explicit ASTPrinter(llvm::raw_ostream &out) : os(out) {}

  void printNode(ASTNode const &node);
  void print(llvm::ArrayRef<ASTNode> nodes);
  void print(ASTNode const &node) { printNode(node); }
};

} // namespace scheme::ast
