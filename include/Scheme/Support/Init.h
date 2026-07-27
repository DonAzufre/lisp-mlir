#pragma once

namespace mlir {
class MLIRContext;
}

namespace scheme {

/// Register all Scheme compiler dialects (SchemeCore + CPS) with the given
/// MLIRContext.  The dialects are loaded eagerly.
void registerAllSchemeDialects(mlir::MLIRContext &context);

} // namespace scheme
