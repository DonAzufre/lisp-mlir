add_mlir_library(SchemeAST
  ASTNodes.cpp
  Reader.cpp
  ASTPrinter.cpp

  LINK_LIBS PUBLIC
  SchemeReader
  LLVMSupport
)
