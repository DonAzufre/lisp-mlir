# CPS Dialect

> **Status**: Placeholder — will be populated during M6 (CPS).

## Summary

The CPS (Continuation-Passing Style) dialect provides an explicit representation of continuations for the Scheme compiler. See `docs/plan.md` section 11 for the detailed specification.

Key operations (M6):
- `cps.func`, `cps.make_cont`, `cps.invoke`
- `cps.tail_call`, `cps.tail_apply`, `cps.halt`
