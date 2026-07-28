#include <Scheme/AST/ASTNodes.h>
#include <Scheme/AST/ASTPrinter.h>
#include <Scheme/AST/DatumReader.h>
#include <Scheme/AST/ExprParser.h>
#include <Scheme/Frontend/Desugar.h>
#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/Tokenizer.h>
#include <gtest/gtest.h>
#include <sstream>

namespace {

using namespace scheme;

auto parseAndDesugar(llvm::StringRef src) -> std::string {
  DiagnosticsEngine diags;
  Tokenizer t(src, diags);
  auto tokens = t.tokenize();
  datum::DatumReader dr(tokens, diags);
  auto datums = dr.readAll();
  ast::ExprParser ep(diags);
  auto ast = ep.parseTopLevel(datums);

  frontend::desugar(ast, diags);

  if (diags.hasErrors()) return "ERROR";

  std::string result;
  llvm::raw_string_ostream os(result);
  ast::ASTPrinter printer(os);
  printer.print(ast);
  return result;
}

} // namespace

TEST(DesugarTest, CondTwoClauses) {
  auto s = parseAndDesugar("(cond ((= x 1) 'a) (else 'b))");
  EXPECT_NE(s, "ERROR");
  EXPECT_TRUE(s.find("if") != std::string::npos);
}

TEST(DesugarTest, AndTwo) {
  auto s = parseAndDesugar("(and a b)");
  EXPECT_NE(s, "ERROR");
}

TEST(DesugarTest, AndEmpty) {
  auto s = parseAndDesugar("(and)");
  EXPECT_TRUE(s.find("#t") != std::string::npos);
}

TEST(DesugarTest, OrEmpty) {
  auto s = parseAndDesugar("(or)");
  EXPECT_TRUE(s.find("#f") != std::string::npos);
}

TEST(DesugarTest, When) {
  auto s = parseAndDesugar("(when #t 1)");
  EXPECT_NE(s, "ERROR");
  EXPECT_TRUE(s.find("if") != std::string::npos);
}

TEST(DesugarTest, Unless) {
  auto s = parseAndDesugar("(unless #t 1)");
  EXPECT_NE(s, "ERROR");
  EXPECT_TRUE(s.find("if") != std::string::npos);
}
