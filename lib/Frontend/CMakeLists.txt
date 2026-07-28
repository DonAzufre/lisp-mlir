add_mlir_library(SchemeFrontend
  Desugar.cpp

  LINK_LIBS PUBLIC
  SchemeAST
  LLVMSupport
)
