#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/Tokenizer.h>
#include <gtest/gtest.h>
#include <llvm/ADT/StringRef.h>

namespace {

auto tokenize(llvm::StringRef src) -> std::vector<scheme::Token> {
  scheme::DiagnosticsEngine diags;
  scheme::Tokenizer t(src, diags);
  auto tokens = t.tokenize();
  // The last token is always Eof — strip it for convenience
  if (!tokens.empty() && tokens.back().is(scheme::TokenKind::Eof))
    tokens.pop_back();
  return tokens;
}

} // namespace

// ---------------------------------------------------------------------------
// Basic token types
// ---------------------------------------------------------------------------

TEST(TokenizerTest, EmptyFile) {
  auto tokens = tokenize("");
  EXPECT_TRUE(tokens.empty());
}

TEST(TokenizerTest, Integers) {
  {
    auto t = tokenize("0");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Integer));
    EXPECT_EQ(t[0].spelling, "0");
  }
  {
    auto t = tokenize("42");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Integer));
    EXPECT_EQ(t[0].spelling, "42");
  }
  {
    auto t = tokenize("-42");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Integer));
    EXPECT_EQ(t[0].spelling, "-42");
  }
  {
    auto t = tokenize("+42");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Integer));
    EXPECT_EQ(t[0].spelling, "+42");
  }
}

TEST(TokenizerTest, Floats) {
  auto t = tokenize("3.14");
  ASSERT_EQ(t.size(), 1u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::Float));

  auto t2 = tokenize("1e10");
  ASSERT_EQ(t2.size(), 1u);
  EXPECT_TRUE(t2[0].is(scheme::TokenKind::Float));

  auto t3 = tokenize("2.5e-3");
  ASSERT_EQ(t3.size(), 1u);
  EXPECT_TRUE(t3[0].is(scheme::TokenKind::Float));
}

TEST(TokenizerTest, Booleans) {
  {
    auto t = tokenize("#t");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Boolean));
    EXPECT_EQ(t[0].spelling, "#t");
  }
  {
    auto t = tokenize("#f");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Boolean));
    EXPECT_EQ(t[0].spelling, "#f");
  }
}

TEST(TokenizerTest, Characters) {
  {
    auto t = tokenize("#\\a");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Character));
  }
  {
    auto t = tokenize("#\\space");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Character));
  }
  {
    auto t = tokenize("#\\newline");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(t[0].is(scheme::TokenKind::Character));
  }
}

TEST(TokenizerTest, Strings) {
  auto t = tokenize("\"hello\"");
  ASSERT_EQ(t.size(), 1u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::String));
  EXPECT_EQ(t[0].spelling, "\"hello\"");
}

TEST(TokenizerTest, StringEscapes) {
  auto t = tokenize("\"a\\\"b\"");
  ASSERT_EQ(t.size(), 1u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::String));
}

TEST(TokenizerTest, Identifiers) {
  auto t = tokenize("foo");
  ASSERT_EQ(t.size(), 1u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::Identifier));
  EXPECT_EQ(t[0].spelling, "foo");

  auto t2 = tokenize("list?");
  ASSERT_EQ(t2.size(), 1u);
  EXPECT_TRUE(t2[0].is(scheme::TokenKind::Identifier));
  EXPECT_EQ(t2[0].spelling, "list?");

  auto t3 = tokenize("+");
  ASSERT_EQ(t3.size(), 1u);
  EXPECT_TRUE(t3[0].is(scheme::TokenKind::Identifier));
  EXPECT_EQ(t3[0].spelling, "+");
}

TEST(TokenizerTest, Parens) {
  auto t = tokenize("()");
  ASSERT_EQ(t.size(), 2u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::LParen));
  EXPECT_TRUE(t[1].is(scheme::TokenKind::RParen));
}

TEST(TokenizerTest, Dot) {
  auto t = tokenize("(a . b)");
  ASSERT_EQ(t.size(), 5u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::LParen));
  EXPECT_TRUE(t[2].is(scheme::TokenKind::Dot));
}

TEST(TokenizerTest, Quote) {
  auto t = tokenize("'a");
  ASSERT_EQ(t.size(), 2u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::Quote));
  EXPECT_TRUE(t[1].is(scheme::TokenKind::Identifier));
}

TEST(TokenizerTest, Vector) {
  auto t = tokenize("#(1 2 3)");
  ASSERT_GE(t.size(), 1u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::VecLParen));
}

TEST(TokenizerTest, LineComment) {
  auto t = tokenize("; this is a comment\n42");
  ASSERT_EQ(t.size(), 1u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::Integer));
  EXPECT_EQ(t[0].spelling, "42");
}

TEST(TokenizerTest, DatumComment) {
  // #; now produces a DatumComment token; the datum reader handles skipping
  auto t = tokenize("#;42 #t");
  ASSERT_EQ(t.size(), 3u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::DatumComment));
  EXPECT_TRUE(t[1].is(scheme::TokenKind::Integer));
  EXPECT_TRUE(t[2].is(scheme::TokenKind::Boolean));
}

TEST(TokenizerTest, WhitespaceMixed) {
  auto t = tokenize("  ( foo  \t 42\n  )  ");
  ASSERT_EQ(t.size(), 4u);
  EXPECT_TRUE(t[0].is(scheme::TokenKind::LParen));
  EXPECT_TRUE(t[1].is(scheme::TokenKind::Identifier));
  EXPECT_TRUE(t[2].is(scheme::TokenKind::Integer));
  EXPECT_TRUE(t[3].is(scheme::TokenKind::RParen));
}
