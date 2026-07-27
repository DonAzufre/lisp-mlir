# Toolchain

## LLVM/MLIR

| Item | Value |
|------|-------|
| **LLVM Version** | 22.1.8 |
| **Install Path** | `/home/ribes/tools/LLVM-22.1.8-Linux-X64` |
| **Build Type** | Static libraries only (no .so) |
| **Compiler** | `clang++` (22.1.8) |
| **Linker** | `ld.lld` |
| **MLIR Tools** | `mlir-opt`, `mlir-tblgen`, `mlir-translate`, `mlir-rewrite` |
| **TableGen** | `mlir-tblgen`, `llvm-tblgen` (all TD includes available) |

## Build System

| Item | Value |
|------|-------|
| **CMake** | 3.28.3 |
| **Generator** | Ninja |
| **C++ Standard** | C++17 |

## CMake Configuration

```bash
cmake -S . -B build -G Ninja \
  -DLLVM_DIR=/home/ribes/tools/LLVM-22.1.8-Linux-X64/lib/cmake/llvm \
  -DMLIR_DIR=/home/ribes/tools/LLVM-22.1.8-Linux-X64/lib/cmake/mlir \
  -DCMAKE_BUILD_TYPE=Debug
```

## Known Limitations

- **No FileCheck CLI binary** — the LLVM binary distribution ships `libLLVMFileCheck.a` but no standalone `FileCheck` tool. Lit/FileCheck-based MLIR testing is not configured in M0.
- **No lit** — the `lit` Python test runner is not bundled. M0 uses gtest only.
- **gtest** — obtained via CMake FetchContent at configure time (requires network access to GitHub).
- **Static-only link** — all LLVM/MLIR libraries are `.a` archives. Executables will be large.

## API Version Notes

- LLVM 22.1.8 is the baseline. The project targets this specific version.
- MLIR C++ API differences from other LLVM versions should be documented here.
- The `add_mlir_dialect()` CMake function from `AddMLIR.cmake` is used for out-of-tree dialect registration.
