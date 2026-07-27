#include <Scheme/Support/Init.h>
#include <Scheme/Dialect/SchemeCore/SchemeCoreDialect.h>
#include <Scheme/Dialect/CPS/CPSDialect.h>
#include <mlir/IR/MLIRContext.h>
#include <mlir/IR/Dialect.h>
#include <gtest/gtest.h>

namespace {

TEST(DialectRegistrationTest, SchemeCoreDialectRegistered) {
  mlir::MLIRContext context;
  scheme::registerAllSchemeDialects(context);

  auto const *dialect =
      context.getOrLoadDialect<mlir::scheme::SchemeCoreDialect>();
  ASSERT_NE(dialect, nullptr);
  EXPECT_EQ(dialect->getNamespace(), "scheme_core");
}

TEST(DialectRegistrationTest, CPSDialectRegistered) {
  mlir::MLIRContext context;
  scheme::registerAllSchemeDialects(context);

  auto const *dialect =
      context.getOrLoadDialect<mlir::cps::CPSDialect>();
  ASSERT_NE(dialect, nullptr);
  EXPECT_EQ(dialect->getNamespace(), "cps");
}

TEST(DialectRegistrationTest, BothDialectsRegistered) {
  mlir::MLIRContext context;
  scheme::registerAllSchemeDialects(context);

  EXPECT_NE(context.getOrLoadDialect<mlir::scheme::SchemeCoreDialect>(),
            nullptr);
  EXPECT_NE(context.getOrLoadDialect<mlir::cps::CPSDialect>(), nullptr);
}

} // namespace
