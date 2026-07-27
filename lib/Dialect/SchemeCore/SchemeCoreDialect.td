#ifndef SCHEME_CORE_DIALECT_TD
#define SCHEME_CORE_DIALECT_TD

include "mlir/IR/OpBase.td"
include "mlir/IR/DialectBase.td"

//===----------------------------------------------------------------------===//
// SchemeCore dialect
//===----------------------------------------------------------------------===//
def SchemeCore_Dialect : Dialect {
  let name = "scheme_core";
  let cppNamespace = "::mlir::scheme";
  let summary = "Scheme Core MLIR dialect";
  let description = [{
    The Scheme Core dialect represents Scheme programs in an SSA-based
    intermediate representation after desugaring and before closure
    conversion.  It serves as the first MLIR-level representation in the
    Scheme compiler pipeline.
  }];
  let useDefaultTypePrinterParser = 0;
  let useDefaultAttributePrinterParser = 0;
}

#endif // SCHEME_CORE_DIALECT_TD
