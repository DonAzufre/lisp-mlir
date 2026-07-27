#include <Scheme/AST/ASTReader.h>
#include <charconv>
#include <format>

namespace scheme::ast {

// ---------------------------------------------------------------------------
// Token stream helpers
// ---------------------------------------------------------------------------

auto Reader::peek() const -> Token const & {
  static Token eof{TokenKind::Eof, {}, {}};
  return pos < tokens.size() ? tokens[pos] : eof;
}

auto Reader::advance() -> Token {
  if (pos < tokens.size()) return tokens[pos++];
  return {TokenKind::Eof, {}, {}};
}

auto Reader::match(TokenKind k) const -> bool {
  return !isEOF() && tokens[pos].is(k);
}

// ---------------------------------------------------------------------------
// Literal value parsing
// ---------------------------------------------------------------------------

static auto parseInteger(llvm::StringRef s) -> std::optional<std::int64_t> {
  std::int64_t val = 0;
  auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), val);
  if (ec != std::errc{}) return std::nullopt;
  return val;
}

static auto parseFloat(llvm::StringRef s) -> std::optional<double> {
  double val = 0.0;
  auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), val);
  if (ec != std::errc{}) return std::nullopt;
  return val;
}

static auto parseCharacterName(llvm::StringRef name) -> std::optional<char32_t> {
  if (name == "space") return U' ';
  if (name == "newline") return U'\n';
  if (name == "tab") return U'\t';
  // Single-character names like #\a, #\(
  if (name.size() == 1) return static_cast<char32_t>(name[0]);
  return std::nullopt;
}

static auto unescapeString(llvm::StringRef raw) -> std::string {
  // raw includes surrounding quotes: "hello\n"
  auto inner = raw.substr(1, raw.size() - 2);
  std::string result;
  result.reserve(inner.size());
  for (std::size_t i = 0; i < inner.size(); ++i) {
    if (inner[i] == '\\' && i + 1 < inner.size()) {
      switch (inner[i + 1]) {
      case '\\': result += '\\'; break;
      case '"':  result += '"'; break;
      case 'n':  result += '\n'; break;
      case 'r':  result += '\r'; break;
      case 't':  result += '\t'; break;
      default:   result += inner[i + 1]; break;
      }
      ++i;
    } else {
      result += inner[i];
    }
  }
  return result;
}

// ---------------------------------------------------------------------------
// Reader::readAtom — single token → AST
// ---------------------------------------------------------------------------

auto Reader::readAtom() -> ASTNodePtr {
  auto tok = peek();
  SourceLocation loc = tok.location;

  switch (tok.kind) {
  case TokenKind::Boolean: {
    advance();
    return makeNodePtr(LiteralExpr{loc, tok.spelling == "#t"});
  }
  case TokenKind::Integer: {
    advance();
    auto val = parseInteger(tok.spelling);
    if (!val) {
      diags.error(loc, "invalid integer: " + tok.spelling.str());
      return makeNodePtr(LiteralExpr{loc, std::int64_t{0}});
    }
    return makeNodePtr(LiteralExpr{loc, *val});
  }
  case TokenKind::Float: {
    advance();
    auto val = parseFloat(tok.spelling);
    if (!val) {
      diags.error(loc, "invalid float: " + tok.spelling.str());
      return makeNodePtr(LiteralExpr{loc, 0.0});
    }
    return makeNodePtr(LiteralExpr{loc, *val});
  }
  case TokenKind::String: {
    advance();
    auto unescaped = unescapeString(tok.spelling);
    return makeNodePtr(LiteralExpr{loc, std::move(unescaped)});
  }
  case TokenKind::Character: {
    advance();
    // tok.spelling is e.g. "#\\a", "#\\space", "#\\newline"
    auto name = tok.spelling.substr(2); // skip "#\"
    auto ch = parseCharacterName(name);
    if (!ch) {
      diags.error(loc, "invalid character: " + tok.spelling.str());
      return makeNodePtr(LiteralExpr{loc, char32_t{0}});
    }
    return makeNodePtr(LiteralExpr{loc, *ch});
  }
  case TokenKind::Identifier: {
    advance();
    return makeNodePtr(VariableExpr{loc, tok.spelling.str()});
  }
  case TokenKind::Quote: {
    return readQuoted();
  }
  case TokenKind::LParen: {
    return readList();
  }
  case TokenKind::VecLParen: {
    return readVector();
  }
  default:
    diags.error(loc, "unexpected token: " + tok.spelling.str());
    advance();
    return makeNodePtr(LiteralExpr{loc, std::monostate{}});
  }
}

auto Reader::readDatum() -> ASTNodePtr { return readAtom(); }

auto Reader::readQuoted() -> ASTNodePtr {
  auto loc = advance().location;
  auto datum = readDatum();
  return makeNodePtr(QuoteExpr{loc, std::move(datum)});
}

// ---------------------------------------------------------------------------
// List parsing — collect elements recursively, dispatch on first element
// ---------------------------------------------------------------------------

auto Reader::readList() -> ASTNodePtr {
  auto lParenLoc = advance().location; // consume (
  std::vector<ASTNodePtr> elements;
  bool dotted = false;

  while (!isEOF() && !match(TokenKind::RParen)) {
    if (match(TokenKind::Dot)) {
      auto dotLoc = advance().location; // consume .
      // Must be followed by exactly one element, then RParen
      if (isEOF() || match(TokenKind::RParen)) {
        diags.error(dotLoc, "dotted list: expected element after '.'");
        break;
      }
      elements.push_back(readDatum());
      dotted = true;
      if (!match(TokenKind::RParen)) {
        diags.error(peek().location,
                    "dotted list: expected ')' after last element");
      }
      break;
    }
    elements.push_back(readDatum());
  }

  if (!match(TokenKind::RParen)) {
    diags.error(lParenLoc, "unterminated list");
    return makeNodePtr(LiteralExpr{lParenLoc, std::monostate{}});
  }
  advance(); // consume )

  if (elements.empty())
    return makeNodePtr(LiteralExpr{lParenLoc, std::monostate{}});

  return dispatchList(std::move(elements), lParenLoc);
}

// ---------------------------------------------------------------------------
// Vector parsing
// ---------------------------------------------------------------------------

auto Reader::readVector() -> ASTNodePtr {
  auto loc = advance().location; // consume #(
  VectorExpr vec;
  vec.loc = loc;

  while (!isEOF() && !match(TokenKind::RParen))
    vec.elements.push_back(readDatum());

  if (!match(TokenKind::RParen))
    diags.error(loc, "unterminated vector");
  else
    advance();

  return makeNodePtr(std::move(vec));
}

// ---------------------------------------------------------------------------
// Special form dispatch — elements are already-parsed AST nodes
// ---------------------------------------------------------------------------

auto Reader::dispatchList(std::vector<ASTNodePtr> elements, SourceLocation loc)
    -> ASTNodePtr {
  if (elements.empty())
    return makeNodePtr(LiteralExpr{loc, std::monostate{}});

  auto &first = *elements[0];

  if (!first.is<VariableExpr>()) {
    // Not an identifier head → generic application
    auto callee = std::move(elements[0]);
    std::vector<ASTNodePtr> args;
    for (std::size_t i = 1; i < elements.size(); ++i)
      args.push_back(std::move(elements[i]));
    return makeNodePtr(CallExpr{loc, std::move(callee), std::move(args)});
  }

  auto const &kw = first.as<VariableExpr>().name;
  auto rest = [&]() -> std::vector<ASTNodePtr> {
    std::vector<ASTNodePtr> r;
    for (std::size_t i = 1; i < elements.size(); ++i)
      r.push_back(std::move(elements[i]));
    return r;
  };

  if (kw == "quote") {
    auto args = rest();
    if (args.size() != 1) {
      diags.error(loc, "quote requires exactly one argument");
      return makeNodePtr(LiteralExpr{loc, std::monostate{}});
    }
    return makeNodePtr(QuoteExpr{loc, std::move(args[0])});
  }

  if (kw == "lambda") {
    auto args = rest();
    if (args.empty()) {
      diags.error(loc, "lambda requires parameter list");
      return makeNodePtr(LiteralExpr{loc, std::monostate{}});
    }

    LambdaExpr lam;
    lam.loc = loc;

    // Parse parameter list from first element.
    // (x) is parsed as CallExpr(callee=VariableExpr("x"), args=[]).
    // We need to handle both (lambda (a b) body) and (lambda args body).
    auto &paramNode = *args[0];
    if (auto *var = std::get_if<VariableExpr>(&paramNode.node)) {
      // (lambda args body...)
      lam.params.push_back(var->name);
      lam.variadic = true;
    } else if (auto *call = std::get_if<CallExpr>(&paramNode.node)) {
      // (lambda (a b) body...) or (lambda (x) body)
      // The callee of the CallExpr is the first "arg" in the param list
      if (call->callee && call->callee->is<VariableExpr>())
        lam.params.push_back(call->callee->as<VariableExpr>().name);
      for (auto const &a : call->args) {
        if (a && a->is<VariableExpr>())
          lam.params.push_back(a->as<VariableExpr>().name);
      }
    } else {
      diags.error(paramNode.is<LiteralExpr>() &&
                          std::holds_alternative<std::monostate>(
                              paramNode.as<LiteralExpr>().value)
                      ? loc
                      : paramNode.as<LiteralExpr>().loc,
                  "lambda: invalid parameter list");
    }

    // Read body
    for (std::size_t i = 1; i < args.size(); ++i)
      lam.body.push_back(std::move(args[i]));

    return makeNodePtr(std::move(lam));
  }

  if (kw == "if") {
    auto args = rest();
    IfExpr ifExpr;
    ifExpr.loc = loc;
    if (args.size() >= 1) ifExpr.test = std::move(args[0]);
    if (args.size() >= 2) ifExpr.consequent = std::move(args[1]);
    if (args.size() >= 3) ifExpr.alternate = std::move(args[2]);
    return makeNodePtr(std::move(ifExpr));
  }

  if (kw == "begin") {
    BeginExpr begin;
    begin.loc = loc;
    begin.exprs = rest();
    return makeNodePtr(std::move(begin));
  }

  if (kw == "set!") {
    auto args = rest();
    SetExpr setExpr;
    setExpr.loc = loc;
    if (args.size() >= 1 && args[0]->is<VariableExpr>()) {
      setExpr.name = args[0]->as<VariableExpr>().name;
    } else {
      diags.error(loc, "set!: expected identifier");
      return makeNodePtr(std::move(setExpr));
    }
    if (args.size() >= 2)
      setExpr.value = std::move(args[1]);
    return makeNodePtr(std::move(setExpr));
  }

  if (kw == "define") {
    auto args = rest();
    if (args.empty()) {
      diags.error(loc, "define: missing variable name");
      return makeNodePtr(DefineExpr{loc});
    }

    DefineExpr def;
    def.loc = loc;

    // (define name value) or (define (name params...) body...)
    auto &firstArg = *args[0];
    if (auto *call = std::get_if<CallExpr>(&firstArg.node)) {
      // Function form: (define (name params...) body...)
      def.name = call->callee && call->callee->is<VariableExpr>()
                     ? call->callee->as<VariableExpr>().name
                     : "";
      std::vector<std::string> params;
      for (auto const &p : call->args) {
        if (p && p->is<VariableExpr>()) params.push_back(p->as<VariableExpr>().name);
      }
      def.params = std::move(params);
      // Body
      std::vector<ASTNodePtr> body;
      for (std::size_t i = 1; i < args.size(); ++i)
        body.push_back(std::move(args[i]));
      if (body.size() == 1)
        def.value = std::move(body[0]);
      else if (body.size() > 1)
        def.value = makeNodePtr(BeginExpr{loc, std::move(body)});
    } else if (firstArg.is<VariableExpr>()) {
      // Variable form: (define name value)
      def.name = firstArg.as<VariableExpr>().name;
      if (args.size() >= 2)
        def.value = std::move(args[1]);
    } else {
      diags.error(loc, "define: expected identifier or function form");
    }

    return makeNodePtr(std::move(def));
  }

  // Generic application: (f args...)
  {
    auto callee = std::move(elements[0]);
    std::vector<ASTNodePtr> cdr;
    for (std::size_t i = 1; i < elements.size(); ++i)
      cdr.push_back(std::move(elements[i]));
    return makeNodePtr(CallExpr{loc, std::move(callee), std::move(cdr)});
  }
}

// ---------------------------------------------------------------------------
// Top-level read
// ---------------------------------------------------------------------------

auto Reader::read() -> std::vector<ASTNode> {
  std::vector<ASTNode> nodes;
  while (!isEOF()) {
    auto tok = peek();
    if (tok.is(TokenKind::RParen) || tok.is(TokenKind::Dot)) {
      diags.error(tok.location,
                  "unexpected " + tok.spelling.str() + " at top level");
      advance();
      continue;
    }
    auto node = readDatum();
    if (node) nodes.push_back(std::move(*node));
  }
  return nodes;
}

} // namespace scheme::ast
