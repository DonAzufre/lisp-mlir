#ifndef CPS_DIALECT_TD
#define CPS_DIALECT_TD

include "mlir/IR/OpBase.td"
include "mlir/IR/DialectBase.td"

//===----------------------------------------------------------------------===//
// CPS dialect
//===----------------------------------------------------------------------===//
def CPS_Dialect : Dialect {
  let name = "cps";
  let cppNamespace = "::mlir::cps";
  let summary = "Continuation-Passing Style MLIR dialect";
  let description = [{
    The CPS dialect provides an explicit representation of continuations
    in Scheme programs.  It is used for tail-call identification,
    continuation beta reduction, inlining, dead continuation elimination,
    and escape analysis before eventual direct-style recovery.
  }];
  let useDefaultTypePrinterParser = 0;
  let useDefaultAttributePrinterParser = 0;
}

#endif // CPS_DIALECT_TD
