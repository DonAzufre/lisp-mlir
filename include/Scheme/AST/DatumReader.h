#pragma once

#include <Scheme/AST/Datum.h>
#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/Token.h>
#include <llvm/ADT/ArrayRef.h>
#include <vector>

namespace scheme::datum {

class DatumReader {
  llvm::ArrayRef<Token> tokens;
  std::size_t pos = 0;
  DiagnosticsEngine &diags;

  [[nodiscard]] auto peek() const -> Token const &;
  auto advance() -> Token;
  [[nodiscard]] auto match(TokenKind k) const -> bool;
  [[nodiscard]] auto isEOF() const -> bool { return peek().is(TokenKind::Eof); }

  [[nodiscard]] auto readDatum() -> DatumPtr;
  [[nodiscard]] auto readAtom() -> DatumPtr;
  [[nodiscard]] auto readList() -> DatumPtr;
  [[nodiscard]] auto readVector() -> DatumPtr;
  [[nodiscard]] auto readQuoted() -> DatumPtr;

public:
  DatumReader(llvm::ArrayRef<Token> toks, DiagnosticsEngine &d)
      : tokens(toks), diags(d) {}

  [[nodiscard]] auto readAll() -> std::vector<Datum>;
};

} // namespace scheme::datum
