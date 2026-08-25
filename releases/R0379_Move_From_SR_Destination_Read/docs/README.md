# R0379 — Documentation

## No new ADR

A correctness fix inside existing handlers, plus one additive parameter
on ADR-0017's `ea_write`. No new mechanism, no boundary moved, no CPU
state, no dispatch change.

The parameter is worth one note. ADR-0017 Decision 8 makes adoption of
the generic layer a per-family choice; R0379 shows that adopting it also
means deciding, per family, whether the destination is read. R0368
adopted the layer for Scc and inherited MOVE's non-reading behaviour
without noticing. The parameter makes that decision explicit at every
call site instead of implicit in which function was reached for.
