#pragma once

#include <Scheme/AST/ASTNodes.h>
#include <Scheme/AST/Datum.h>
#include <Scheme/Reader/Diagnostics.h>
#include <llvm/ADT/ArrayRef.h>
#include <vector>

namespace scheme::ast {

class ExprParser {
  DiagnosticsEngine &diags;

  [[nodiscard]] static auto toVector(datum::Datum const &listDatum)
      -> std::vector<datum::Datum const *>;

  [[nodiscard]] auto parseExpression(datum::Datum const &d) -> ASTNodePtr;

  [[nodiscard]] auto parseQuote(datum::Datum const &list, SourceLocation loc)
      -> ASTNodePtr;
  [[nodiscard]] auto parseLambda(datum::Datum const &list, SourceLocation loc)
      -> ASTNodePtr;
  [[nodiscard]] auto parseIf(datum::Datum const &list, SourceLocation loc)
      -> ASTNodePtr;
  [[nodiscard]] auto parseBegin(datum::Datum const &list, SourceLocation loc)
      -> ASTNodePtr;
  [[nodiscard]] auto parseSet(datum::Datum const &list, SourceLocation loc)
      -> ASTNodePtr;
  [[nodiscard]] auto parseDefine(datum::Datum const &list, SourceLocation loc)
      -> ASTNodePtr;
  [[nodiscard]] auto parseApplication(datum::Datum const &list,
                                      SourceLocation loc) -> ASTNodePtr;

public:
  explicit ExprParser(DiagnosticsEngine &d) : diags(d) {}

  [[nodiscard]] auto parseTopLevel(llvm::ArrayRef<datum::Datum> datums)
      -> std::vector<ASTNode>;
};

} // namespace scheme::ast
