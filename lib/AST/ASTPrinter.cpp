#include <Scheme/AST/ASTPrinter.h>

namespace scheme::ast {

void ASTPrinter::printIndent() {
  for (int i = 0; i < indentLevel; ++i) os << "  ";
}

void ASTPrinter::printNode(ASTNode const &node) {
  node.visit([this](auto const &n) {
    using T = std::decay_t<decltype(n)>;
    if constexpr (std::same_as<T, LiteralExpr>) printLiteral(n);
    else if constexpr (std::same_as<T, VariableExpr>) printVariable(n);
    else if constexpr (std::same_as<T, QuoteExpr>) printQuote(n);
    else if constexpr (std::same_as<T, LambdaExpr>) printLambda(n);
    else if constexpr (std::same_as<T, IfExpr>) printIf(n);
    else if constexpr (std::same_as<T, BeginExpr>) printBegin(n);
    else if constexpr (std::same_as<T, SetExpr>) printSet(n);
    else if constexpr (std::same_as<T, DefineExpr>) printDefine(n);
    else if constexpr (std::same_as<T, CallExpr>) printCall(n);
    else if constexpr (std::same_as<T, VectorExpr>) printVector(n);
  });
}

void ASTPrinter::printLiteral(LiteralExpr const &lit) {
  os << literalToString(lit.value);
}

void ASTPrinter::printVariable(VariableExpr const &var) { os << var.name; }

void ASTPrinter::printQuote(QuoteExpr const &q) {
  os << "'";
  if (q.datum) printNode(*q.datum);
}

void ASTPrinter::printLambda(LambdaExpr const &lam) {
  os << "(lambda ";
  if (lam.variadic) {
    os << lam.params[0];
  } else if (!lam.restParam.empty()) {
    os << "(";
    for (std::size_t i = 0; i < lam.params.size(); ++i) {
      if (i > 0) os << " ";
      os << lam.params[i];
    }
    os << " . " << lam.restParam << ")";
  } else {
    os << "(";
    for (std::size_t i = 0; i < lam.params.size(); ++i) {
      if (i > 0) os << " ";
      os << lam.params[i];
    }
    os << ")";
  }
  for (auto const &b : lam.body)
    if (b) { os << " "; printNode(*b); }
  os << ")";
}

void ASTPrinter::printIf(IfExpr const &ifExpr) {
  os << "(if ";
  if (ifExpr.test) printNode(*ifExpr.test);
  os << " ";
  if (ifExpr.consequent) printNode(*ifExpr.consequent);
  if (ifExpr.alternate) { os << " "; printNode(*ifExpr.alternate); }
  os << ")";
}

void ASTPrinter::printBegin(BeginExpr const &begin) {
  os << "(begin";
  for (auto const &e : begin.exprs)
    if (e) { os << " "; printNode(*e); }
  os << ")";
}

void ASTPrinter::printSet(SetExpr const &set) {
  os << "(set! " << set.name << " ";
  if (set.value) printNode(*set.value);
  os << ")";
}

void ASTPrinter::printDefine(DefineExpr const &def) {
  os << "(define ";
  if (def.params.has_value()) {
    os << "(" << def.name;
    for (auto const &p : *def.params) os << " " << p;
    os << ")";
  } else {
    os << def.name;
  }
  os << " ";
  if (def.value) printNode(*def.value);
  os << ")";
}

void ASTPrinter::printCall(CallExpr const &call) {
  os << "(";
  if (call.callee) printNode(*call.callee);
  for (auto const &a : call.args)
    if (a) { os << " "; printNode(*a); }
  os << ")";
}

void ASTPrinter::printVector(VectorExpr const &vec) {
  os << "#(";
  for (std::size_t i = 0; i < vec.elements.size(); ++i) {
    if (i > 0) os << " ";
    if (vec.elements[i]) printNode(*vec.elements[i]);
  }
  os << ")";
}

// ---------------------------------------------------------------------------
// Top-level
// ---------------------------------------------------------------------------

void ASTPrinter::print(llvm::ArrayRef<ASTNode> nodes) {
  for (auto const &n : nodes) {
    printNode(n);
    os << "\n";
  }
}

} // namespace scheme::ast
