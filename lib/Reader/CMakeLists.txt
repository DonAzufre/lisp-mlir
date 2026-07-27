add_mlir_library(SchemeReader
  SourceLocation.cpp
  SourceManager.cpp
  Tokenizer.cpp
  Diagnostics.cpp

  LINK_LIBS PUBLIC
  LLVMSupport
)
