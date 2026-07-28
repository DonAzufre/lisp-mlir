#include <Scheme/Reader/Tokenizer.h>
#include <charconv>
#include <format>

namespace scheme {

// ---------------------------------------------------------------------------
// TokenKind → string
// ---------------------------------------------------------------------------

auto toString(TokenKind kind) -> llvm::StringRef {
  constexpr llvm::StringLiteral names[] = {"(",  ")",    "#(", ".",    "'",
                                           "#t/#f", "int", "float", "char",
                                           "string", "id", "#;", "<eof>"};
  return names[static_cast<int>(kind)];
}

// ---------------------------------------------------------------------------
// Character helpers
// ---------------------------------------------------------------------------

static auto isDigit(char c) -> bool { return c >= '0' && c <= '9'; }
static auto isAlpha(char c) -> bool {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
static auto isIdentStart(char c) -> bool {
  return isAlpha(c) || c == '+' || c == '-' || c == '*' || c == '/' ||
         c == '=' || c == '<' || c == '>' || c == '?' || c == '!' ||
         c == '_' || c == '$' || c == '%' || c == '&' || c == '^' ||
         c == '~' || c == ':' || c == '@';
}
static auto isIdentChar(char c) -> bool {
  return isIdentStart(c) || isDigit(c) || c == '.';
}

// ---------------------------------------------------------------------------
// Fixnum range for 64-bit with 3-bit tag
// ---------------------------------------------------------------------------

static constexpr std::int64_t FIXNUM_MIN = -(std::int64_t{1} << 60);
static constexpr std::int64_t FIXNUM_MAX = (std::int64_t{1} << 60) - 1;

// ---------------------------------------------------------------------------
// Valid Scheme named characters (R6RS subset for M1)
// ---------------------------------------------------------------------------

static auto isValidCharName(llvm::StringRef name) -> bool {
  return name == "space" || name == "newline" || name == "tab";
}

// ---------------------------------------------------------------------------
// Tokenizer implementation
// ---------------------------------------------------------------------------

auto Tokenizer::peek() const -> char {
  return isEOF() ? '\0' : buffer[pos];
}

auto Tokenizer::advance() -> char {
  if (isEOF()) return '\0';
  char c = buffer[pos++];
  if (c == '\n') { ++line; column = 1; }
  else { ++column; }
  return c;
}

void Tokenizer::skipWhitespace() {
  while (!isEOF()) {
    switch (peek()) {
    case ' ': case '\t': case '\r': case '\n': advance(); break;
    case ';': skipLineComment(); break;
    default: return;
    }
  }
}

void Tokenizer::skipLineComment() {
  while (!isEOF() && peek() != '\n') advance();
}

void Tokenizer::skipDatumComment() {
  skipWhitespace();
  if (isEOF()) return;
  char c = peek();
  switch (c) {
  case '(': case '[': case '#': {
    int depth = 1;
    advance();
    while (depth > 0 && !isEOF()) {
      char inner = advance();
      switch (inner) {
      case '(': case '[': ++depth; break;
      case ')': case ']': --depth; break;
      case '"':
        while (!isEOF()) { char s = advance(); if (s == '"') break; if (s == '\\') advance(); }
        break;
      case ';': skipLineComment(); break;
      default: break;
      }
    }
    break;
  }
  case '"': {
    advance();
    while (!isEOF()) { char s = advance(); if (s == '"') break; if (s == '\\') advance(); }
    break;
  }
  default:
    if (c == '\'') { advance(); skipDatumComment(); }
    else if (isDigit(c) || c == '+' || c == '-' || c == '.') {
      while (!isEOF() && !llvm::StringRef(" \t\n\r();\"").contains(peek()))
        advance();
    } else {
      while (!isEOF() && !llvm::StringRef(" \t\n\r();\"").contains(peek()))
        advance();
    }
    break;
  }
}

auto Tokenizer::makeToken(TokenKind kind, std::size_t start, std::size_t len,
                          unsigned startLine, unsigned startCol) -> Token {
  SourceLocation loc;
  loc.byteOffset = start;
  loc.length = len;
  loc.line = startLine;
  loc.column = startCol;
  return Token{kind, buffer.substr(start, len), loc};
}

auto Tokenizer::readNumber(char first) -> Token {
  auto start = pos - 1;
  unsigned const startLine = line;
  unsigned const startCol = column > 1 ? column - 1 : 1; // approximate before advance
  bool isFloat = false;

  while (!isEOF()) {
    char c = peek();
    if (isDigit(c)) { advance(); continue; }
    if (c == '.' || c == 'e' || c == 'E') {
      isFloat = true;
      advance();
      if (!isEOF() && (peek() == '+' || peek() == '-')) advance();
      continue;
    }
    if (c == '+' || c == '-') break;
    break;
  }

  auto len = pos - start;
  auto tok = makeToken(isFloat ? TokenKind::Float : TokenKind::Integer, start,
                       len, startLine, startCol);

  if (!isFloat) {
    auto str = buffer.substr(start, len);
    std::int64_t val = 0;
    auto [ptr, ec] =
        std::from_chars(str.data(), str.data() + str.size(), val);
    if (ec == std::errc{} && (val < FIXNUM_MIN || val > FIXNUM_MAX)) {
      diags.error(tok.location,
                  "integer literal " + str.str() + " exceeds fixnum range");
    } else if (ec != std::errc{}) {
      diags.error(tok.location, "invalid integer literal: " + str.str());
    }
  }
  return tok;
}

auto Tokenizer::readString() -> Token {
  auto start = pos - 1; // include opening "
  unsigned const startLine = line;
  unsigned const startCol = column > 1 ? column - 1 : 1;

  while (!isEOF()) {
    char c = advance();
    if (c == '"') break;
    if (c == '\\') {
      if (isEOF()) {
        diags.error(makeToken(TokenKind::String, start, pos - start,
                              startLine, startCol).location,
                    "unterminated string escape");
        break;
      }
      char esc = advance();
      switch (esc) {
      case '\\': case '"': case 'n': case 'r': case 't': break;
      default:
        diags.error(makeToken(TokenKind::String, start, pos - start,
                              startLine, startCol).location,
                    std::format("invalid string escape: \\{}", esc));
        break;
      }
    }
  }
  auto len = pos - start;
  return makeToken(TokenKind::String, start, len, startLine, startCol);
}

auto Tokenizer::readIdentifier(char first) -> Token {
  auto start = pos - 1;
  unsigned const startLine = line;
  unsigned const startCol = column > 1 ? column - 1 : 1;
  while (!isEOF() && isIdentChar(peek())) advance();
  auto len = pos - start;
  return makeToken(TokenKind::Identifier, start, len, startLine, startCol);
}

Token Tokenizer::readCharacter() {
  auto start = pos - 2;
  unsigned L = line;
  unsigned C = column > 2 ? column - 2 : 1;
  if (!isEOF() && isAlpha(peek())) {
    while (!isEOF() && isAlpha(peek())) advance();
    auto name = buffer.substr(start + 2, pos - start - 2);
    if (name.size() > 1 && !isValidCharName(name)) {
      SourceLocation loc;
      loc.byteOffset = start;
      loc.length = pos - start;
      loc.line = L;
      loc.column = C;
      diags.error(loc,
                  std::format("invalid character name: #\\{}", name.str()));
    }
  } else if (!isEOF()) {
    advance();
  }
  return makeToken(TokenKind::Character, start, pos - start, L, C);
}

auto Tokenizer::readBoolean(bool /*value*/, std::size_t start, std::size_t len)
    -> Token {
  // line/col are not recomputed for booleans — caller sets them via
  // makeToken defaults (line=0, col=0 means "unset")
  return makeToken(TokenKind::Boolean, start, len);
}

auto Tokenizer::readSharp() -> Token {
  auto start = pos - 1;
  if (isEOF()) {
    return makeToken(TokenKind::Identifier, start, pos - start, line,
                     column > 0 ? column - 1 : 1);
  }
  char c = peek();
  switch (c) {
  case 't': advance(); return readBoolean(true, start, pos - start);
  case 'f': advance(); return readBoolean(false, start, pos - start);
  case '\\': advance(); return readCharacter();
  case '(': advance(); return makeToken(TokenKind::VecLParen, start, pos - start,
                                         line, column > 1 ? column - 1 : 1);
  default:
    while (!isEOF() && isIdentChar(peek())) advance();
    return makeToken(TokenKind::Identifier, start, pos - start, line,
                     column > static_cast<unsigned>(pos - start)
                         ? column - static_cast<unsigned>(pos - start)
                         : 1);
  }
}

auto Tokenizer::tokenize() -> std::vector<Token> {
  std::vector<Token> tokens;
  for (;;) {
    skipWhitespace();
    if (isEOF()) break;

    unsigned startLine = line;
    unsigned startCol = column;

    char c = peek();
    switch (c) {
    case '(': advance(); tokens.push_back(makeToken(TokenKind::LParen, pos - 1, 1, startLine, startCol)); break;
    case ')': advance(); tokens.push_back(makeToken(TokenKind::RParen, pos - 1, 1, startLine, startCol)); break;
    case '\'': advance(); tokens.push_back(makeToken(TokenKind::Quote, pos - 1, 1, startLine, startCol)); break;
    case '.': {
      advance();
      if (isEOF() || (!isIdentChar(peek()) && peek() != '.')) {
        tokens.push_back(makeToken(TokenKind::Dot, pos - 1, 1, startLine, startCol));
      } else {
        tokens.push_back(readIdentifier(c));
      }
      break;
    }
    case '"':
      advance();
      tokens.push_back(readString());
      break;
    case '#':
      advance();
      if (!isEOF() && peek() == ';') {
        advance();
        tokens.push_back(makeToken(TokenKind::DatumComment, pos - 2, 2,
                                   startLine, startCol));
      } else {
        tokens.push_back(readSharp());
      }
      break;
    default:
      if (isDigit(c) ||
          ((c == '+' || c == '-') && pos + 1 < buffer.size() &&
           (isDigit(buffer[pos + 1]) ||
            (pos + 2 < buffer.size() && buffer[pos + 1] == '.' &&
             isDigit(buffer[pos + 2]))))) {
        tokens.push_back(readNumber(advance()));
      } else if (isIdentStart(c)) {
        tokens.push_back(readIdentifier(advance()));
      } else {
        advance();
        tokens.push_back(makeToken(TokenKind::Identifier, pos - 1, 1, startLine, startCol));
      }
      break;
    }
  }
  // Add EOF marker
  SourceLocation eofLoc;
  eofLoc.byteOffset = buffer.size();
  eofLoc.length = 0;
  eofLoc.line = line;
  eofLoc.column = column;
  tokens.push_back(Token{TokenKind::Eof, {}, eofLoc});
  return tokens;
}

} // namespace scheme
