# R0393 — Tests

Six added to `test_cpu_timing_mul_div.c`, three per family, covering
the divide-by-zero entry cost that had no coverage at all.

They matter more than most: **the reference corpus has no
divide-by-zero case in either family**, so these are the only thing
standing behind vector 5's entry cost. Each pair spans the EA addend -
zero (`Dn`) and non-zero (`(An)`, `(xxx).L`) - because a `Dn`-only
test passes against a handler that ignores the addend.

Each also asserts `pc` reached the handler, so the test cannot pass
against an execution that never trapped.
