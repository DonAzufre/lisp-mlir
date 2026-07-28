add_mlir_library(SchemeAST
  ASTNodes.cpp
  ASTPrinter.cpp
  DatumPrinter.cpp
  DatumReader.cpp
  ExprParser.cpp

  LINK_LIBS PUBLIC
  SchemeReader
  LLVMSupport
)
