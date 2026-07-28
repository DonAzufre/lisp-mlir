#include <Scheme/AST/ExprParser.h>
#include <unordered_set>

namespace scheme::ast {

using datum::Datum;

// Deep-copy a datum (needed because variant holds unique_ptr via PairDatum)
static auto copyDatum(Datum const &src) -> datum::DatumPtr;
static auto copyDatum(Datum const &src) -> datum::DatumPtr {
  auto result = src.visit([&](auto const &v) -> datum::DatumPtr {
    using T = std::decay_t<decltype(v)>;
    if constexpr (std::same_as<T, datum::PairDatum>) {
      auto car = v.car ? copyDatum(*v.car) : nullptr;
      auto cdr = v.cdr ? copyDatum(*v.cdr) : nullptr;
      return datum::makeDatum(src.span,
                              datum::PairDatum{std::move(car), std::move(cdr)});
    } else if constexpr (std::same_as<T, datum::VectorDatum>) {
      std::vector<datum::DatumPtr> elems;
      for (auto const &e : v.elements)
        elems.push_back(e ? copyDatum(*e) : nullptr);
      return datum::makeDatum(src.span, datum::VectorDatum{std::move(elems)});
    } else if constexpr (std::same_as<T, datum::NilDatum>) {
      return datum::makeDatum(src.span, datum::NilDatum{});
    } else if constexpr (std::same_as<T, datum::BooleanDatum>) {
      return datum::makeDatum(src.span, datum::BooleanDatum{v.value});
    } else if constexpr (std::same_as<T, datum::IntegerDatum>) {
      return datum::makeDatum(src.span, datum::IntegerDatum{v.value});
    } else if constexpr (std::same_as<T, datum::FloatDatum>) {
      return datum::makeDatum(src.span, datum::FloatDatum{v.value});
    } else if constexpr (std::same_as<T, datum::CharacterDatum>) {
      return datum::makeDatum(src.span, datum::CharacterDatum{v.value});
    } else if constexpr (std::same_as<T, datum::StringDatum>) {
      return datum::makeDatum(src.span, datum::StringDatum{v.value});
    } else if constexpr (std::same_as<T, datum::SymbolDatum>) {
      return datum::makeDatum(src.span, datum::SymbolDatum{v.name});
    }
  });
  return result;
}

// ---------------------------------------------------------------------------
auto ExprParser::toVector(Datum const &listDatum)
    -> std::vector<Datum const *> {
  std::vector<Datum const *> result;
  Datum const *cur = &listDatum;
  while (auto const *pair = std::get_if<datum::PairDatum>(&cur->value)) {
    if (pair->car) result.push_back(pair->car.get());
    cur = pair->cdr.get();
    if (!cur) break;
  }
  if (cur && !cur->is<datum::NilDatum>()) result.push_back(cur);
  return result;
}

// ---------------------------------------------------------------------------
auto ExprParser::parseExpression(Datum const &datum) -> ASTNodePtr {
  if (auto const *sym = std::get_if<datum::SymbolDatum>(&datum.value))
    return makeNodePtr(VariableExpr{datum.span, sym->name});
  if (auto const *pair = std::get_if<datum::PairDatum>(&datum.value)) {
    if (pair->car && pair->car->is<datum::SymbolDatum>()) {
      auto const &kw = pair->car->as<datum::SymbolDatum>().name;
      if (kw == "quote") return parseQuote(datum, datum.span);
      if (kw == "lambda") return parseLambda(datum, datum.span);
      if (kw == "if") return parseIf(datum, datum.span);
      if (kw == "begin") return parseBegin(datum, datum.span);
      if (kw == "set!") return parseSet(datum, datum.span);
      if (kw == "define") return parseDefine(datum, datum.span);
    }
    return parseApplication(datum, datum.span);
  }
  if (auto const *b = std::get_if<datum::BooleanDatum>(&datum.value))
    return makeNodePtr(LiteralExpr{datum.span, b->value});
  if (auto const *i = std::get_if<datum::IntegerDatum>(&datum.value))
    return makeNodePtr(LiteralExpr{datum.span, i->value});
  if (auto const *f = std::get_if<datum::FloatDatum>(&datum.value))
    return makeNodePtr(LiteralExpr{datum.span, f->value});
  if (auto const *c = std::get_if<datum::CharacterDatum>(&datum.value))
    return makeNodePtr(LiteralExpr{datum.span, c->value});
  if (auto const *s = std::get_if<datum::StringDatum>(&datum.value))
    return makeNodePtr(LiteralExpr{datum.span, s->value});
  if (std::holds_alternative<datum::NilDatum>(datum.value)) {
    diags.error(datum.span, "empty list () is not a valid expression");
    return nullptr;
  }
  if (auto const *v = std::get_if<datum::VectorDatum>(&datum.value)) {
    VectorExpr vec;
    vec.loc = datum.span;
    for (auto const &e : v->elements)
      if (e) {
        auto expr = parseExpression(*e);
        if (expr) vec.elements.push_back(std::move(expr));
      }
    return makeNodePtr(std::move(vec));
  }
  return nullptr;
}

// ---------------------------------------------------------------------------
auto ExprParser::parseQuote(Datum const &list, SourceLocation loc)
    -> ASTNodePtr {
  auto elements = toVector(list);
  if (elements.size() != 2) {
    diags.error(loc, "quote requires exactly one argument");
    return nullptr;
  }
  auto const &pairRoot = list.as<datum::PairDatum>();
  auto cdr = pairRoot.cdr.get();
  if (!cdr || !cdr->is<datum::PairDatum>()) {
    diags.error(loc, "quote requires exactly one argument");
    return nullptr;
  }
  auto const &cdrPair = cdr->as<datum::PairDatum>();
  if (!cdrPair.car) {
    diags.error(loc, "quote: missing datum");
    return nullptr;
  }
  auto quotedCopy = copyDatum(*cdrPair.car);
  return makeNodePtr(QuoteExpr{loc, std::move(quotedCopy)});
}

auto ExprParser::parseLambda(Datum const &list, SourceLocation loc)
    -> ASTNodePtr {
  auto elements = toVector(list);
  if (elements.size() < 3) {
    diags.error(loc, "lambda requires parameter list and at least one body expression");
    return nullptr;
  }
  LambdaExpr lam;
  lam.loc = loc;
  auto *formalsDatum = elements[1];

  if (auto const *sym =
          std::get_if<datum::SymbolDatum>(&formalsDatum->value)) {
    lam.restParam = sym->name;
  } else if (auto const *formList =
                 std::get_if<datum::PairDatum>(&formalsDatum->value)) {
    Datum const *cur = formalsDatum;
    std::unordered_set<std::string> seen;
    while (auto const *p = std::get_if<datum::PairDatum>(&cur->value)) {
      if (!p->car) break;
      if (auto const *pSym =
              std::get_if<datum::SymbolDatum>(&p->car->value)) {
        if (!seen.insert(pSym->name).second)
          diags.error(p->car->span, "duplicate parameter: " + pSym->name);
        lam.fixedParams.push_back(pSym->name);
      } else {
        diags.error(p->car->span, "lambda: parameters must be symbols");
      }
      cur = p->cdr.get();
      if (!cur) break;
    }
    if (cur && !cur->is<datum::NilDatum>()) {
      if (auto const *restSym =
              std::get_if<datum::SymbolDatum>(&cur->value))
        lam.restParam = restSym->name;
      else
        diags.error(cur->span, "lambda: rest parameter must be a symbol");
    }
  } else if (formalsDatum->is<datum::NilDatum>()) {
    // empty params list — ok
  } else {
    diags.error(formalsDatum->span, "lambda: invalid parameter list");
    return nullptr;
  }
  for (std::size_t i = 2; i < elements.size(); ++i) {
    auto expr = parseExpression(*elements[i]);
    if (expr) lam.body.push_back(std::move(expr));
  }
  if (lam.body.empty()) {
    diags.error(loc, "lambda: expected at least one body expression");
    return nullptr;
  }
  return makeNodePtr(std::move(lam));
}

auto ExprParser::parseIf(Datum const &list, SourceLocation loc) -> ASTNodePtr {
  auto elements = toVector(list);
  if (elements.size() < 3 || elements.size() > 4) {
    diags.error(loc, "if requires 2 or 3 arguments");
    return nullptr;
  }
  IfExpr ifExpr;
  ifExpr.loc = loc;
  ifExpr.test = parseExpression(*elements[1]);
  ifExpr.consequent = parseExpression(*elements[2]);
  if (elements.size() == 4) ifExpr.alternate = parseExpression(*elements[3]);
  return makeNodePtr(std::move(ifExpr));
}

auto ExprParser::parseBegin(Datum const &list, SourceLocation loc)
    -> ASTNodePtr {
  auto elements = toVector(list);
  BeginExpr begin;
  begin.loc = loc;
  for (std::size_t i = 1; i < elements.size(); ++i) {
    auto expr = parseExpression(*elements[i]);
    if (expr) begin.exprs.push_back(std::move(expr));
  }
  return makeNodePtr(std::move(begin));
}

auto ExprParser::parseSet(Datum const &list, SourceLocation loc)
    -> ASTNodePtr {
  auto elements = toVector(list);
  if (elements.size() != 3) {
    diags.error(loc, "set! requires exactly 2 arguments");
    return nullptr;
  }
  auto const *nameSym =
      std::get_if<datum::SymbolDatum>(&elements[1]->value);
  if (!nameSym) {
    diags.error(elements[1]->span, "set!: first argument must be an identifier");
    return nullptr;
  }
  SetExpr setExpr;
  setExpr.loc = loc;
  setExpr.name = nameSym->name;
  setExpr.value = parseExpression(*elements[2]);
  return makeNodePtr(std::move(setExpr));
}

auto ExprParser::parseDefine(Datum const &list, SourceLocation loc)
    -> ASTNodePtr {
  auto elements = toVector(list);
  if (elements.size() < 3) {
    diags.error(loc, "define requires at least 2 arguments");
    return nullptr;
  }
  DefineExpr def;
  def.loc = loc;
  auto &second = *elements[1];

  if (auto const *nameSym =
          std::get_if<datum::SymbolDatum>(&second.value)) {
    def.name = nameSym->name;
    def.value = parseExpression(*elements[2]);
    return makeNodePtr(std::move(def));
  }

  if (auto const *formList =
          std::get_if<datum::PairDatum>(&second.value)) {
    if (!formList->car || !formList->car->is<datum::SymbolDatum>()) {
      diags.error(formList->car ? formList->car->span : second.span,
                  "define: function name must be a symbol");
      return nullptr;
    }
    def.name = formList->car->as<datum::SymbolDatum>().name;

    std::vector<std::string> params;
    std::unordered_set<std::string> seen;
    Datum const *cur = formList->cdr.get();
    bool valid = true;
    while (cur && cur->is<datum::PairDatum>()) {
      auto const &p = cur->as<datum::PairDatum>();
      if (!p.car || !p.car->is<datum::SymbolDatum>()) {
        diags.error(p.car ? p.car->span : cur->span,
                    "define: parameter must be a symbol");
        valid = false;
        break;
      }
      auto const &pSym = p.car->as<datum::SymbolDatum>();
      if (!seen.insert(pSym.name).second)
        diags.error(p.car->span, "duplicate parameter: " + pSym.name);
      params.push_back(pSym.name);
      cur = p.cdr.get();
    }
    if (cur && !cur->is<datum::NilDatum>()) {
      diags.error(cur->span, "define: invalid parameter list");
      valid = false;
    }
    if (valid) def.params = std::move(params);

    std::vector<ASTNodePtr> body;
    for (std::size_t i = 2; i < elements.size(); ++i) {
      auto expr = parseExpression(*elements[i]);
      if (expr) body.push_back(std::move(expr));
    }
    if (body.empty()) {
      diags.error(loc, "define: function form requires at least one body expression");
      return makeNodePtr(std::move(def));
    }
    def.value = (body.size() == 1)
                    ? std::move(body[0])
                    : makeNodePtr(BeginExpr{loc, std::move(body)});
    return makeNodePtr(std::move(def));
  }
  diags.error(second.span, "define: expected variable name or function form");
  return nullptr;
}

auto ExprParser::parseApplication(Datum const &list, SourceLocation loc)
    -> ASTNodePtr {
  auto elements = toVector(list);
  if (elements.empty()) {
    diags.error(loc, "empty list is not a valid expression");
    return nullptr;
  }
  auto const &pair = list.as<datum::PairDatum>();
  auto const *last = pair.cdr.get();
  while (last && last->is<datum::PairDatum>())
    last = last->as<datum::PairDatum>().cdr.get();
  if (last && !last->is<datum::NilDatum>()) {
    diags.error(loc, "dotted list cannot be used as an expression");
    return nullptr;
  }
  auto callee = parseExpression(*elements[0]);
  if (!callee) return nullptr;
  std::vector<ASTNodePtr> args;
  for (std::size_t i = 1; i < elements.size(); ++i) {
    auto arg = parseExpression(*elements[i]);
    if (arg) args.push_back(std::move(arg));
  }
  return makeNodePtr(CallExpr{loc, std::move(callee), std::move(args)});
}

auto ExprParser::parseTopLevel(llvm::ArrayRef<datum::Datum> datums)
    -> std::vector<ASTNode> {
  std::vector<ASTNode> result;
  for (auto const &d : datums) {
    auto expr = parseExpression(d);
    if (expr) result.push_back(std::move(*expr));
  }
  return result;
}

} // namespace scheme::ast
