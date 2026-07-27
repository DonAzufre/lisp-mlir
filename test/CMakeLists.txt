# ---------------------------------------------------------------------------
# Google Test via FetchContent
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.15.2
)
# Prevent gtest from installing itself
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# ---------------------------------------------------------------------------
# Dialect registration test
# ---------------------------------------------------------------------------
add_executable(dialect_registration_test
  Support/dialect_registration_test.cpp
)

target_link_libraries(dialect_registration_test PRIVATE
  GTest::gtest_main
  SchemeSupport
)

# Register with CTest
include(GoogleTest)
gtest_discover_tests(dialect_registration_test)
