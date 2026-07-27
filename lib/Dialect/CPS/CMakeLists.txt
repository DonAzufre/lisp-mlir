# TableGen: generate dialect boilerplate
add_mlir_dialect(CPSDialect cps)

# Dialect library
add_mlir_library(SchemeCPS
  CPSDialect.cpp

  DEPENDS
  MLIRCPSDialectIncGen

  LINK_LIBS PUBLIC
  MLIRIR
  MLIRSupport
)

# Ensure the build directory (where generated .inc files live) is visible
target_include_directories(SchemeCPS
  PUBLIC
  ${CMAKE_CURRENT_BINARY_DIR}
)
