#include <Scheme/Support/Init.h>
#include <Scheme/Dialect/SchemeCore/SchemeCoreDialect.h>
#include <Scheme/Dialect/CPS/CPSDialect.h>
#include <mlir/IR/MLIRContext.h>

namespace scheme {

void registerAllSchemeDialects(mlir::MLIRContext &context) {
  context.getOrLoadDialect<mlir::scheme::SchemeCoreDialect>();
  context.getOrLoadDialect<mlir::cps::CPSDialect>();
}

} // namespace scheme
