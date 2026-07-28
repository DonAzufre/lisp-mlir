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
| **C++ Standard** | C++20 |

## CMake Configuration

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_C_COMPILER=/home/ribes/tools/LLVM-22.1.8-Linux-X64/bin/clang \
  -DCMAKE_CXX_COMPILER=/home/ribes/tools/LLVM-22.1.8-Linux-X64/bin/clang++ \
  -DLLVM_DIR=/home/ribes/tools/LLVM-22.1.8-Linux-X64/lib/cmake/llvm \
  -DMLIR_DIR=/home/ribes/tools/LLVM-22.1.8-Linux-X64/lib/cmake/mlir \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
ln -sf build/compile_commands.json .
```

## Architecture

```
Tokenizer → DatumReader (tokens→Datum) → ExpressionParser (Datum→AST)
```

## Known Limitations

- **gtest** — obtained via CMake FetchContent (requires network)
- **Static-only link** — all LLVM/MLIR libraries are `.a` archives
- **No FileCheck, no lit** — M0 uses gtest only
