# ---------------------------------------------------------------------------
# Google Test via FetchContent
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.15.2
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

# Test targets need exceptions (gtest uses them internally)
function(add_scheme_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE GTest::gtest_main)
  target_compile_options(${name} PRIVATE -fexceptions)
  gtest_discover_tests(${name})
endfunction()

# ---------------------------------------------------------------------------
# Dialect registration test (M0)
# ---------------------------------------------------------------------------
add_scheme_test(dialect_registration_test Support/dialect_registration_test.cpp)
target_link_libraries(dialect_registration_test PRIVATE SchemeSupport)

# ---------------------------------------------------------------------------
# Tokenizer tests (M1)
# ---------------------------------------------------------------------------
add_scheme_test(tokenizer_test Reader/tokenizer_test.cpp)
target_link_libraries(tokenizer_test PRIVATE SchemeReader)

# ---------------------------------------------------------------------------
# Reader tests (M1)
# ---------------------------------------------------------------------------
add_scheme_test(reader_test Reader/reader_test.cpp)
target_link_libraries(reader_test PRIVATE SchemeAST)

# ---------------------------------------------------------------------------
# Desugar tests (M2)
# ---------------------------------------------------------------------------
add_scheme_test(desugar_test Frontend/desugar_test.cpp)
target_link_libraries(desugar_test PRIVATE SchemeFrontend SchemeAST SchemeReader)
