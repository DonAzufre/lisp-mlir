# Known Limitations

> **Status**: Updated for M1 refactor (Datum/Expression separation).

## M0
- No Scheme source processing — `schemec` only initializes MLIR dialects
- SchemeCore and CPS dialects are empty (no operations or types)
- No runtime, GC, JIT, or AOT support

## M1
- No derived syntax expansion (let, let*, letrec, cond, and, or, when, unless, do)
- No binding resolution (all variable references are unresolved strings)
- No internal define normalization
- UTF-8 support limited to ASCII subset for named characters
- Source location uses linear scan for offset→line:col (no line table cache)
- No SourceBuffer registry (single-file compilation only)

## Non-Goals (First Version)

See `docs/plan.md` section 2.2 for the complete list.
