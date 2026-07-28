#include <Scheme/Dialect/SchemeCore/SchemeCoreDialect.h>

#include "SchemeCoreDialectDialect.cpp.inc"
#include "SchemeCoreDialect.cpp.inc"
#include "SchemeCoreDialectTypes.cpp.inc"

namespace mlir::scheme {

void SchemeCoreDialect::initialize() {
  // No operations or types registered yet — will be added incrementally
}

} // namespace mlir::scheme
