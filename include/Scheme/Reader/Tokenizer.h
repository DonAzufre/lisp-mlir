#pragma once

#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/Token.h>
#include <llvm/ADT/StringRef.h>
#include <vector>

namespace scheme {

class Tokenizer {
  llvm::StringRef buffer;
  std::size_t pos = 0;
  unsigned line = 1;
  unsigned column = 1;
  DiagnosticsEngine &diags;

  [[nodiscard]] auto isEOF() const -> bool { return pos >= buffer.size(); }
  [[nodiscard]] auto peek() const -> char;
  auto advance() -> char;
  void skipWhitespace();
  void skipLineComment();
  void skipDatumComment();

  [[nodiscard]] auto readNumber(char first) -> Token;
  [[nodiscard]] auto readString() -> Token;
  [[nodiscard]] auto readIdentifier(char first) -> Token;
  [[nodiscard]] auto readCharacter() -> Token;
  [[nodiscard]] auto readBoolean(bool value, std::size_t start, std::size_t len)
      -> Token;
  [[nodiscard]] auto readSharp() -> Token;

  [[nodiscard]] auto makeToken(TokenKind kind, std::size_t start,
                               std::size_t len, unsigned startLine = 0,
                               unsigned startCol = 0) -> Token;

public:
  Tokenizer(llvm::StringRef buf, DiagnosticsEngine &d)
      : buffer(buf), diags(d) {}

  [[nodiscard]] auto tokenize() -> std::vector<Token>;
};

} // namespace scheme
