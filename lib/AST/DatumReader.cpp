#include <Scheme/AST/DatumReader.h>
#include <charconv>

namespace scheme::datum {

// ---------------------------------------------------------------------------
// Token stream helpers
// ---------------------------------------------------------------------------

auto DatumReader::peek() const -> Token const & {
  static Token eof{TokenKind::Eof, {}, {}};
  return pos < tokens.size() ? tokens[pos] : eof;
}

auto DatumReader::advance() -> Token {
  if (pos < tokens.size()) return tokens[pos++];
  return {TokenKind::Eof, {}, {}};
}

auto DatumReader::match(TokenKind k) const -> bool {
  return !isEOF() && tokens[pos].is(k);
}

// ---------------------------------------------------------------------------
// Atom parsing — each atom becomes a concrete Datum leaf
// ---------------------------------------------------------------------------

auto DatumReader::readAtom() -> DatumPtr {
  auto tok = peek();
  auto loc = tok.location;

  switch (tok.kind) {
  case TokenKind::Boolean:
    advance();
    return makeDatum(loc, BooleanDatum{tok.spelling == "#t"});

  case TokenKind::Integer: {
    advance();
    std::int64_t val = 0;
    auto [ptr, ec] =
        std::from_chars(tok.spelling.data(),
                        tok.spelling.data() + tok.spelling.size(), val);
    if (ec != std::errc{} || ptr != tok.spelling.data() + tok.spelling.size()) {
      diags.error(loc, "invalid integer: " + tok.spelling.str());
      return makeDatum(loc, IntegerDatum{0});
    }
    return makeDatum(loc, IntegerDatum{val});
  }

  case TokenKind::Float: {
    advance();
    double val = 0.0;
    auto [ptr, ec] =
        std::from_chars(tok.spelling.data(),
                        tok.spelling.data() + tok.spelling.size(), val);
    if (ec != std::errc{} || ptr != tok.spelling.data() + tok.spelling.size()) {
      diags.error(loc, "invalid float: " + tok.spelling.str());
      return makeDatum(loc, FloatDatum{0.0});
    }
    return makeDatum(loc, FloatDatum{val});
  }

  case TokenKind::String: {
    advance();
    // raw includes quotes — strip and unescape
    auto inner = tok.spelling.substr(1, tok.spelling.size() - 2);
    std::string unescaped;
    unescaped.reserve(inner.size());
    for (std::size_t i = 0; i < inner.size(); ++i) {
      if (inner[i] == '\\' && i + 1 < inner.size()) {
        switch (inner[i + 1]) {
        case '\\': unescaped += '\\'; break;
        case '"':  unescaped += '"'; break;
        case 'n':  unescaped += '\n'; break;
        case 'r':  unescaped += '\r'; break;
        case 't':  unescaped += '\t'; break;
        default:   unescaped += inner[i + 1]; break;
        }
        ++i;
      } else {
        unescaped += inner[i];
      }
    }
    return makeDatum(loc, StringDatum{std::move(unescaped)});
  }

  case TokenKind::Character: {
    advance();
    auto name = tok.spelling.substr(2); // skip "#\"
    char32_t ch = 0;
    if (name == "space") ch = U' ';
    else if (name == "newline") ch = U'\n';
    else if (name == "tab") ch = U'\t';
    else if (name.size() == 1) ch = static_cast<char32_t>(name[0]);
    else {
      diags.error(loc, "invalid character: " + tok.spelling.str());
      return makeDatum(loc, CharacterDatum{0});
    }
    return makeDatum(loc, CharacterDatum{ch});
  }

  case TokenKind::Identifier:
    advance();
    return makeDatum(loc, SymbolDatum{tok.spelling.str()});

  case TokenKind::Quote:
    return readQuoted();

  case TokenKind::LParen:
    return readList();

  case TokenKind::VecLParen:
    return readVector();

  case TokenKind::DatumComment: {
    advance();
    readDatum(); // discard one datum
    return nullptr; // no datum produced
  }

  default:
    diags.error(loc, "unexpected token: " + tok.spelling.str());
    advance();
    return makeDatum(loc, NilDatum{});
  }
}

auto DatumReader::readDatum() -> DatumPtr {
  // Skip datum comments at top of readDatum
  while (!isEOF() && match(TokenKind::DatumComment)) {
    advance();
    readDatum(); // discard
  }
  if (isEOF()) return nullptr;
  return readAtom();
}

auto DatumReader::readQuoted() -> DatumPtr {
  auto loc = advance().location; // consume '
  auto quoted = readDatum();
  // Represent 'x as (scheme-quote x) internally via PairDatum
  auto car = makeDatum(loc, SymbolDatum{"quote"});
  auto cdr = makeDatum(loc, PairDatum{std::move(quoted),
                                       makeDatum(loc, NilDatum{})});
  return makeDatum(loc, PairDatum{std::move(car), std::move(cdr)});
}

auto DatumReader::readList() -> DatumPtr {
  auto lParenLoc = advance().location; // consume (
  std::vector<DatumPtr> elements;

  while (!isEOF() && !match(TokenKind::RParen)) {
    if (match(TokenKind::Dot)) {
      auto dotLoc = advance().location;
      if (isEOF() || match(TokenKind::RParen)) {
        diags.error(dotLoc, "dotted list: expected element after '.'");
        break;
      }
      // Read cdr datum
      auto cdr = readDatum();
      if (!match(TokenKind::RParen))
        diags.error(peek().location,
                    "dotted list: expected ')' after last element");
      else
        advance(); // consume )
      // Build dotted pair chain from elements + cdr
      DatumPtr result = std::move(cdr);
      for (auto it = elements.rbegin(); it != elements.rend(); ++it) {
        result = makeDatum(lParenLoc,
                           PairDatum{std::move(*it), std::move(result)});
      }
      return result;
    }
    auto d = readDatum();
    if (d) elements.push_back(std::move(d));
  }

  if (!match(TokenKind::RParen)) {
    diags.error(lParenLoc, "unterminated list");
    return makeDatum(lParenLoc, NilDatum{});
  }
  advance(); // consume )

  // Build proper list: chain of pairs ending with nil
  DatumPtr result = makeDatum(lParenLoc, NilDatum{});
  for (auto it = elements.rbegin(); it != elements.rend(); ++it) {
    result = makeDatum(lParenLoc,
                       PairDatum{std::move(*it), std::move(result)});
  }
  return result;
}

auto DatumReader::readVector() -> DatumPtr {
  auto loc = advance().location; // consume #(
  std::vector<DatumPtr> elements;
  while (!isEOF() && !match(TokenKind::RParen)) {
    auto d = readDatum();
    if (d) elements.push_back(std::move(d));
  }
  if (!match(TokenKind::RParen))
    diags.error(loc, "unterminated vector");
  else
    advance();
  return makeDatum(loc, VectorDatum{std::move(elements)});
}

auto DatumReader::readAll() -> std::vector<Datum> {
  std::vector<Datum> result;
  while (!isEOF()) {
    auto tok = peek();
    if (tok.is(TokenKind::RParen) || tok.is(TokenKind::Dot)) {
      diags.error(tok.location,
                  "unexpected " + tok.spelling.str() + " at top level");
      advance();
      continue;
    }
    auto d = readDatum();
    if (d) result.push_back(std::move(*d));
  }
  return result;
}

} // namespace scheme::datum
