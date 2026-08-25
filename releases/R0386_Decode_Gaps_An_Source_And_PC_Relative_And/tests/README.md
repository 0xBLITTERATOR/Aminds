# R0386 — Tests

**None added**, and none broken except ADR-0018's exact dispatch counts,
which move whenever the table does and were updated to figures predicted
from the arithmetic before being measured.

The behaviour is covered by the reference vectors: all five families go
from refusing 476 and 54 cases to refusing none, with `sr` agreeing
2500/2500 - the check that matters for newly written flag semantics.
