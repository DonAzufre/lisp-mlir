#pragma once

#include <cstdint>
#include <llvm/ADT/StringRef.h>

#include <Scheme/Reader/SourceLocation.h>

namespace scheme {

enum class TokenKind : uint8_t {
  LParen,     // (
  RParen,     // )
  VecLParen,  // #(
  Dot,        // .
  Quote,      // '
  DatumComment, // #;
  Boolean,    // #t, #f
  Integer,    // decimal integer
  Float,      // decimal float
  Character,  // #\x
  String,     // "hello"
  Identifier, // foo, +, list?
  Eof,        // end of file
};

[[nodiscard]] auto toString(TokenKind kind) -> llvm::StringRef;

struct Token {
  TokenKind kind;
  llvm::StringRef spelling;
  SourceLocation location;

  [[nodiscard]] auto is(TokenKind k) const -> bool { return kind == k; }
};

} // namespace scheme
