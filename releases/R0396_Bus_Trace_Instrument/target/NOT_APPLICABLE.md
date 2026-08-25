# R0396 — Bare-Metal Target Validation: Not Applicable

Instrumentation inside the machine model. No HAL change.

Bare-metal RELEVANCE, not validation: the parity predicate is a macro
rather than a cross-module call precisely because the reference target
is bare metal and the bus's denial loop is the machine's hottest path.

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.**
