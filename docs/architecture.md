# Architecture

> **Status**: Placeholder — detailed architecture documentation will be added during M1+.

## Overview

The Scheme compiler is an MLIR/LLVM-based compiler chain for an R6RS-style Scheme subset.

```
Scheme Source -> Reader/Parser -> AST -> Built-in Desugaring
  -> Scheme Core MLIR Dialect -> Closure Conversion
  -> CPS MLIR Dialect -> CPS Analysis/Optimization
  -> Direct-style Recovery -> LLVM Dialect -> LLVM IR
  -> ORC JIT or Object File -> Executable
```

Full architecture details will be documented as each milestone is implemented.
