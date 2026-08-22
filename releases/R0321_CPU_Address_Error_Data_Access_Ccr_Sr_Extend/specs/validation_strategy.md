# R0321 — Validation Strategy

## MOVEM Deferral Confirmed by Signature Inspection, Not by Script Failure

Before running the conversion script, `movem_w_er_transfer`'s own
signature (and its five siblings') were read directly and confirmed
to differ from the `handle_*(am_cpu_t*, am_memory_t*, uint16_t
opcode)` shape the script's own function-boundary regex requires. The
deferral to a dedicated Release was therefore a proactive Gate 0
decision, not something discovered after the script silently produced
zero conversions for these six functions.

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_ccr_sr_extend.c` (18 checks
across 8 test functions): MOVE ea,CCR odd-source trap; MOVE ea,SR
odd-source trap exercised explicitly in Supervisor mode (proving the
alignment check, not a privilege violation, fires); MOVE SR,ea
odd-destination trap, confirmed to fire before any write; ADDX's own
source-side trap; SUBX's own destination-side trap; CMPM's own trap,
confirmed to leave the postincrement uncommitted; UNLK's own odd-
frame-pointer trap; even-address non-interference.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (85 test executables including
`test_cpu_address_error_ccr_sr_extend` itself).
