cmake_minimum_required(VERSION 3.28)

# ---------------------------------------------------------------------------
# Compiler — pass on the cmake command line:
#   -DCMAKE_C_COMPILER=/home/ribes/tools/LLVM-22.1.8-Linux-X64/bin/clang
#   -DCMAKE_CXX_COMPILER=/home/ribes/tools/LLVM-22.1.8-Linux-X64/bin/clang++
# ---------------------------------------------------------------------------

project(SchemeCompiler LANGUAGES CXX C)

# ---------------------------------------------------------------------------
# LLVM / MLIR
# ---------------------------------------------------------------------------
find_package(MLIR REQUIRED CONFIG
  HINTS /home/ribes/tools/LLVM-22.1.8-Linux-X64/lib/cmake/mlir)

include("${MLIR_CMAKE_DIR}/AddMLIR.cmake")
include("${LLVM_CMAKE_DIR}/AddLLVM.cmake")
include(TableGen)

# ---------------------------------------------------------------------------
# C++26 — use the newest standard the toolchain supports
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Compile options — match LLVM's flags where necessary
# ---------------------------------------------------------------------------
add_compile_options(-Wall -Wextra -g)
add_compile_definitions(
  _GNU_SOURCE
  __STDC_CONSTANT_MACROS
  __STDC_FORMAT_MACROS
  __STDC_LIMIT_MACROS
)

if(NOT CMAKE_BUILD_TYPE MATCHES Debug)
  add_compile_options(-O2)
endif()

# LLVM is built without RTTI / exceptions; our dialect code must match
add_compile_options(-fno-rtti -fno-exceptions)

# TableGen needs these include directories at directory scope to resolve .td
# includes (mlir_tablegen uses get_directory_property(INCLUDE_DIRECTORIES)).
include_directories(${MLIR_INCLUDE_DIRS})
include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/include)

# ---------------------------------------------------------------------------
# Subdirectories
# ---------------------------------------------------------------------------
enable_testing()

add_subdirectory(lib/Dialect/SchemeCore)
add_subdirectory(lib/Dialect/CPS)
add_subdirectory(lib/Reader)
add_subdirectory(lib/AST)
add_subdirectory(lib/Support)
add_subdirectory(tools/schemec)
add_subdirectory(test)
