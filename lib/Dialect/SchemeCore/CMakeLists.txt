# TableGen: generate dialect boilerplate
add_mlir_dialect(SchemeCoreDialect scheme_core)

# Dialect library
add_mlir_library(SchemeSchemeCore
  SchemeCoreDialect.cpp

  DEPENDS
  MLIRSchemeCoreDialectIncGen

  LINK_LIBS PUBLIC
  MLIRIR
  MLIRSupport
)

# Ensure the build directory (where generated .inc files live) is visible
target_include_directories(SchemeSchemeCore
  PUBLIC
  ${CMAKE_CURRENT_BINARY_DIR}
)
