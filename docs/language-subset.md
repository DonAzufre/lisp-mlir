# Language Subset

> **Status**: M1 (Reader & AST)

## Pipeline

```
UTF-8 source → Tokenizer → DatumReader (S-expression datums) → ExprParser (expression AST)
```

## Datum types (S-expression data)

- `BooleanDatum` — `#t`, `#f`
- `IntegerDatum` — decimal integers (checked against fixnum range)
- `FloatDatum` — decimal floats
- `CharacterDatum` — Unicode scalar values (named: space, newline, tab; literal: `#\a`)
- `StringDatum` — escaped strings (\\, \", \n, \r, \t)
- `SymbolDatum` — identifiers
- `NilDatum` — `()`
- `PairDatum` — cons cell (car + cdr), supports proper and dotted lists
- `VectorDatum` — `#(elem ...)`

## Expression types

- `LiteralExpr`, `VariableExpr`, `QuoteExpr` (holds DatumPtr), `LambdaExpr`
- `IfExpr`, `BeginExpr`, `SetExpr`, `DefineExpr`, `CallExpr`, `VectorExpr`

## Core syntax (recognized by ExprParser)

```scheme
quote, lambda, if, begin, set!, define, application
```

## Non-goals (M1)

- Derived syntax (let, let*, letrec, cond, and, or, etc.) — scheduled for M2
- Binding resolution (LocalBinding, CapturedBinding, etc.) — M2
- Internal define normalization — M2
