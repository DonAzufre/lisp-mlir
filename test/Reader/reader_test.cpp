#include <Scheme/AST/ASTNodes.h>
#include <Scheme/AST/ASTReader.h>
#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/Tokenizer.h>
#include <gtest/gtest.h>

namespace {

auto parse(llvm::StringRef src) -> std::vector<scheme::ast::ASTNode> {
  scheme::DiagnosticsEngine diags;
  scheme::Tokenizer t(src, diags);
  auto tokens = t.tokenize();
  scheme::ast::Reader r(tokens, diags);
  auto nodes = r.read();
  EXPECT_FALSE(diags.hasErrors()) << "parse errors for: " << src.str();
  return nodes;
}

} // namespace

TEST(ReaderTest, IntegerLiteral) {
  auto nodes = parse("42");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::LiteralExpr>());
}

TEST(ReaderTest, BooleanLiteral) {
  auto nodes = parse("#t");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::LiteralExpr>());
}

TEST(ReaderTest, VariableReference) {
  auto nodes = parse("foo");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::VariableExpr>());
  EXPECT_EQ(nodes[0].as<scheme::ast::VariableExpr>().name, "foo");
}

TEST(ReaderTest, QuoteAbbreviation) {
  auto nodes = parse("'a");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::QuoteExpr>());
}

TEST(ReaderTest, LambdaFixedParams) {
  auto nodes = parse("(lambda (x) x)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::LambdaExpr>());
  auto const &lam = nodes[0].as<scheme::ast::LambdaExpr>();
  ASSERT_EQ(lam.params.size(), 1u);
  EXPECT_EQ(lam.params[0], "x");
  EXPECT_FALSE(lam.variadic);
}

TEST(ReaderTest, LambdaVariadic) {
  auto nodes = parse("(lambda args args)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::LambdaExpr>());
  EXPECT_TRUE(nodes[0].as<scheme::ast::LambdaExpr>().variadic);
}

TEST(ReaderTest, IfExpr) {
  auto nodes = parse("(if #t 1 2)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::IfExpr>());
}

TEST(ReaderTest, BeginExpr) {
  auto nodes = parse("(begin 1 2 3)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::BeginExpr>());
}

TEST(ReaderTest, SetExpr) {
  auto nodes = parse("(set! x 10)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::SetExpr>());
}

TEST(ReaderTest, DefineVariable) {
  auto nodes = parse("(define x 10)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::DefineExpr>());
  auto const &def = nodes[0].as<scheme::ast::DefineExpr>();
  EXPECT_EQ(def.name, "x");
  EXPECT_FALSE(def.params.has_value());
}

TEST(ReaderTest, DefineFunction) {
  auto nodes = parse("(define (f x) (+ x 1))");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::DefineExpr>());
  auto const &def = nodes[0].as<scheme::ast::DefineExpr>();
  EXPECT_EQ(def.name, "f");
  EXPECT_TRUE(def.params.has_value());
}

TEST(ReaderTest, CallExpr) {
  auto nodes = parse("(f a b c)");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::CallExpr>());
  EXPECT_EQ(nodes[0].as<scheme::ast::CallExpr>().args.size(), 3u);
}

TEST(ReaderTest, NestedExpr) {
  auto nodes = parse("(f (g 1) (h 2))");
  ASSERT_EQ(nodes.size(), 1u);
  EXPECT_TRUE(nodes[0].is<scheme::ast::CallExpr>());
}
