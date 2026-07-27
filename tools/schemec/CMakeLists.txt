add_executable(schemec schemec.cpp)

target_link_libraries(schemec PRIVATE
  SchemeSupport
  SchemeSchemeCore
  SchemeCPS
  SchemeReader
  SchemeAST
  MLIRIR
  MLIRSupport
)

# Install to build/bin/
set_target_properties(schemec PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
