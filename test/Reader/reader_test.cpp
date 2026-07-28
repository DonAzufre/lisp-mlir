#include <Scheme/AST/ASTNodes.h>
#include <Scheme/AST/Datum.h>
#include <Scheme/AST/DatumReader.h>
#include <Scheme/AST/ExprParser.h>
#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/Tokenizer.h>
#include <gtest/gtest.h>

namespace {

using namespace scheme;

auto parseExpression(llvm::StringRef src) -> std::vector<ast::ASTNode> {
  DiagnosticsEngine diags;
  Tokenizer t(src, diags);
  auto tokens = t.tokenize();
  datum::DatumReader dr(tokens, diags);
  auto datums = dr.readAll();
  EXPECT_FALSE(diags.hasErrors()) << "datum errors for: " << src.str();
  ast::ExprParser ep(diags);
  auto nodes = ep.parseTopLevel(datums);
  EXPECT_FALSE(diags.hasErrors()) << "parse errors for: " << src.str();
  return nodes;
}

auto readDatums(llvm::StringRef src) -> std::vector<datum::Datum> {
  DiagnosticsEngine diags;
  Tokenizer t(src, diags);
  auto tokens = t.tokenize();
  datum::DatumReader dr(tokens, diags);
  return dr.readAll();
}

} // namespace

// ---------------------------------------------------------------------------
// Datum tests — verify quote preserves raw structure
// ---------------------------------------------------------------------------

TEST(DatumTest, Nil) {
  auto ds = readDatums("()");
  ASSERT_EQ(ds.size(), 1u);
  EXPECT_TRUE(ds[0].is<datum::NilDatum>());
}

TEST(DatumTest, ProperList) {
  auto ds = readDatums("(1 2 3)");
  ASSERT_EQ(ds.size(), 1u);
}

TEST(DatumTest, DottedList) {
  auto ds = readDatums("(a . b)");
  ASSERT_EQ(ds.size(), 1u);
  EXPECT_TRUE(ds[0].is<datum::PairDatum>());
  auto &p = ds[0].as<datum::PairDatum>();
  ASSERT_TRUE(p.cdr);
  EXPECT_TRUE(p.cdr->is<datum::SymbolDatum>());
}

TEST(DatumTest, DottedListCdr) {
  auto ds = readDatums("(a b . c)");
  ASSERT_EQ(ds.size(), 1u);
}

TEST(DatumTest, Vector) {
  auto ds = readDatums("#(1 2 3)");
  ASSERT_EQ(ds.size(), 1u);
  EXPECT_TRUE(ds[0].is<datum::VectorDatum>());
}

TEST(DatumTest, QuotePreservesIfForm) {
  // '(if #t 1 2) — the inner if must remain as raw datum, not parsed
  auto ds = readDatums("'(if #t 1 2)");
  ASSERT_EQ(ds.size(), 1u);
  // Should be a pair representing (quote (if #t 1 2))
  EXPECT_TRUE(ds[0].is<datum::PairDatum>());
}

TEST(DatumTest, QuoteDottedList) {
  auto ds = readDatums("'(a . b)");
  ASSERT_EQ(ds.size(), 1u);
}

TEST(DatumTest, DatumComment) {
  auto ds = readDatums("#;42 #t");
  ASSERT_EQ(ds.size(), 1u);
  EXPECT_TRUE(ds[0].is<datum::BooleanDatum>());
  EXPECT_EQ(ds[0].as<datum::BooleanDatum>().value, true);
}

TEST(DatumTest, NestedDatumComment) {
  auto ds = readDatums("#;#;1 2 3");
  ASSERT_EQ(ds.size(), 1u);
  EXPECT_TRUE(ds[0].is<datum::IntegerDatum>());
  EXPECT_EQ(ds[0].as<datum::IntegerDatum>().value, 3);
}

// ---------------------------------------------------------------------------
// Expression tests
// ---------------------------------------------------------------------------

TEST(ExprTest, Literals) {
  {
    auto nodes = parseExpression("42");
    ASSERT_EQ(nodes.size(), 1u);
    EXPECT_TRUE(nodes[0].is<ast::LiteralExpr>());
  }
  {
    auto nodes = parseExpression("#t");
    ASSERT_EQ(nodes.size(), 1u);
    EXPECT_TRUE(nodes[0].is<ast::LiteralExpr>());
  }
}

TEST(ExprTest, Variable) {
  auto nodes = parseExpression("foo");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::VariableExpr>());
  EXPECT_EQ(nodes[0].as<ast::VariableExpr>().name, "foo");
}

TEST(ExprTest, LambdaFixed) {
  auto nodes = parseExpression("(lambda (x) x)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::LambdaExpr>());
  auto const &lam = nodes[0].as<ast::LambdaExpr>();
  ASSERT_EQ(lam.fixedParams.size(), 1u);
  EXPECT_EQ(lam.fixedParams[0], "x");
  EXPECT_FALSE(lam.restParam.has_value());
  EXPECT_EQ(lam.body.size(), 1u);
}

TEST(ExprTest, LambdaVariadic) {
  auto nodes = parseExpression("(lambda args args)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::LambdaExpr>());
  auto const &lam = nodes[0].as<ast::LambdaExpr>();
  EXPECT_TRUE(lam.fixedParams.empty());
  ASSERT_TRUE(lam.restParam.has_value());
  EXPECT_EQ(*lam.restParam, "args");
}

TEST(ExprTest, LambdaDottedRest) {
  auto nodes = parseExpression("(lambda (a b . rest) rest)");
  ASSERT_EQ(nodes.size(), 1u);
  auto const &lam = nodes[0].as<ast::LambdaExpr>();
  ASSERT_EQ(lam.fixedParams.size(), 2u);
  EXPECT_EQ(lam.fixedParams[0], "a");
  EXPECT_EQ(lam.fixedParams[1], "b");
  ASSERT_TRUE(lam.restParam.has_value());
  EXPECT_EQ(*lam.restParam, "rest");
}

TEST(ExprTest, LambdaEmptyParams) {
  auto nodes = parseExpression("(lambda () 1)");
  ASSERT_EQ(nodes.size(), 1u);
  auto const &lam = nodes[0].as<ast::LambdaExpr>();
  EXPECT_TRUE(lam.fixedParams.empty());
  EXPECT_FALSE(lam.restParam.has_value());
}

TEST(ExprTest, IfExpr) {
  auto nodes = parseExpression("(if #t 1 2)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::IfExpr>());
}

TEST(ExprTest, IfNoAlternate) {
  auto nodes = parseExpression("(if #t 1)");
  ASSERT_EQ(nodes.size(), 1u);
  auto const &ifExpr = nodes[0].as<ast::IfExpr>();
  EXPECT_FALSE(ifExpr.alternate);
}

TEST(ExprTest, BeginExpr) {
  auto nodes = parseExpression("(begin 1 2 3)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::BeginExpr>());
}

TEST(ExprTest, SetExpr) {
  auto nodes = parseExpression("(set! x 10)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::SetExpr>());
  EXPECT_EQ(nodes[0].as<ast::SetExpr>().name, "x");
}

TEST(ExprTest, DefineVariable) {
  auto nodes = parseExpression("(define x 10)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::DefineExpr>());
  auto const &def = nodes[0].as<ast::DefineExpr>();
  EXPECT_EQ(def.name, "x");
  EXPECT_FALSE(def.params.has_value());
}

TEST(ExprTest, DefineFunction) {
  auto nodes = parseExpression("(define (f x) (+ x 1))");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::DefineExpr>());
  auto const &def = nodes[0].as<ast::DefineExpr>();
  EXPECT_EQ(def.name, "f");
  EXPECT_TRUE(def.params.has_value());
}

TEST(ExprTest, CallExpr) {
  auto nodes = parseExpression("(f a b c)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<ast::CallExpr>());
  EXPECT_EQ(nodes[0].as<ast::CallExpr>().args.size(), 3u);
}
