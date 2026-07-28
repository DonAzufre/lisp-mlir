#ifndef SCHEME_CORE_OPS_TD
#define SCHEME_CORE_OPS_TD

include "SchemeCoreTypes.td"
include "mlir/IR/OpBase.td"

def SchemeCore_Dialect : Dialect {
  let name = "scheme_core";
  let cppNamespace = "::mlir::scheme";
  let summary = "Scheme Core MLIR dialect";
  let description = [{
    The Scheme Core dialect represents Scheme programs in an SSA-based
    intermediate representation after desugaring and before closure
    conversion.
  }];
  let useDefaultTypePrinterParser = 0;
  let useDefaultAttributePrinterParser = 0;
}

// Ops will be added in follow-up commits

#endif // SCHEME_CORE_OPS_TD
