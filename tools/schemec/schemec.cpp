#include <Scheme/Support/Init.h>
#include <mlir/IR/MLIRContext.h>

auto main() -> int {
  mlir::MLIRContext context;
  scheme::registerAllSchemeDialects(context);
  // MLIRContext initialized with SchemeCore and CPS dialects — exit cleanly.
}
