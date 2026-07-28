#ifndef SCHEME_CORE_TYPES_TD
#define SCHEME_CORE_TYPES_TD

include "mlir/IR/AttrTypeBase.td"

def Scheme_Value : Type<CPred<"true">, "scheme.value"> {
  let summary = "Untagged Scheme value (uint64_t)";
  let description = [{
    Every Scheme value — immediate or heap pointer — is represented as
    a 64-bit unsigned integer with low 3-bit tag.
  }];
}

#endif // SCHEME_CORE_TYPES_TD
