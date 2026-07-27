add_mlir_library(SchemeSupport
  Init.cpp

  LINK_LIBS PUBLIC
  SchemeSchemeCore
  SchemeCPS
  MLIRIR
  MLIRSupport
)
