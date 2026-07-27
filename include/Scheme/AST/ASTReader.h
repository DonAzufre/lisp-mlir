#pragma once

#include <Scheme/AST/ASTNodes.h>
#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/Token.h>
#include <llvm/ADT/ArrayRef.h>
#include <vector>

namespace scheme::ast {

class Reader {
  llvm::ArrayRef<Token> tokens;
  std::size_t pos = 0;
  DiagnosticsEngine &diags;

  [[nodiscard]] auto peek() const -> Token const &;
  auto advance() -> Token;
  [[nodiscard]] auto match(TokenKind k) const -> bool;
  [[nodiscard]] auto isEOF() const -> bool { return peek().is(TokenKind::Eof); }

  [[nodiscard]] auto readDatum() -> ASTNodePtr;
  [[nodiscard]] auto readList() -> ASTNodePtr;
  [[nodiscard]] auto readVector() -> ASTNodePtr;
  [[nodiscard]] auto readQuoted() -> ASTNodePtr;
  [[nodiscard]] auto readAtom() -> ASTNodePtr;

  [[nodiscard]] auto dispatchList(std::vector<ASTNodePtr> elements,
                                  SourceLocation loc) -> ASTNodePtr;

public:
  Reader(llvm::ArrayRef<Token> toks, DiagnosticsEngine &d)
      : tokens(toks), diags(d) {}

  /// Parse tokens into a sequence of top-level AST nodes.
  [[nodiscard]] auto read() -> std::vector<ASTNode>;
};

} // namespace scheme::ast
