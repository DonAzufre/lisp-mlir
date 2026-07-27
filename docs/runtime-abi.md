# Runtime ABI

> **Status**: Placeholder — will be populated during M3 (Runtime).

## Summary

The runtime ABI defines the calling convention and value representation between compiled Scheme code and the C++ runtime. See `docs/plan.md` sections 6 (Value Model), 8 (Calling ABI), and 7 (GC) for the detailed specification.

Key constraints:
- Stable C ABI shared between AOT and JIT code
- No LLVM C++ types exposed in the runtime ABI
- Unified value representation (`SchemeValue` = `uint64_t`)
