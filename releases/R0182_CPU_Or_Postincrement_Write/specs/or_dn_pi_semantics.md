# Technical Specification — OR.L Dn,(An)+ Semantics
Release: R0182_CPU_Or_Postincrement_Write

## Objective
Derive `OR.L Dn,(An)+`'s encoding as the write-direction mirror of
`OR.L (An)+,Dn` (R0181), mirroring AND's own R0149 establishment
pattern. Closes OR's own Postincrement mechanism at `.L` size, both
directions.

## Encoding

```
OR.L Dn,(An)+: 1000 SSS 100 011 DDD
```

## MATCH derivation

`MATCH = 0x8198`, from OR.L Dn,(An)'s own R0178 `0x8190` via the same
ea-mode `011` `+0x08` step AND's own R0145→R0149 (`0xC190` → `0xC198`)
used — re-derived fresh from OR's own actual R0178 value.

## Read-modify-write THEN increment: reused directly from AND's own
R0149 finding

Confirmed by direct inspection of AND's own `handle_and_l_dn_pi`: read
the old value at the PRE-increment address, compute the OR result,
write it back to that SAME pre-increment address, THEN increment the
address register by 4 — only after a successful write. If the read or
the write fails, the address register remains completely untouched.

## Fallible-operation count

TWO (destination read, destination write; no extension word).

## CCR

OR.L Dn,(An)'s own R0178 formula reused unchanged.

## A7 aliasing

APPLICABLE — the increment reaches usp/ssp itself, re-confirmed in
both privilege modes for the WRITE direction. The stack-alignment
increment exception is NOT APPLICABLE at `.L` size, same as R0181's
own finding.

## PC advancement

`pc += 2` (no extension word).

## The "shared bounds check" finding

In this project's own flat Memory model, read and write at the
identical address share one bounds check, so
`write_failure_leaves_cpu_completely_unchanged` tests always confirm
the documented SUCCESS path instead (a successful destination read
always implies a successful destination write) — reused from R0178's
own finding.

## No adjacency hazard

Confirmed against `OR.L (An)+,Dn` (R0181, opmode `010`) and `OR.L
Dn,(An)` (R0178, ea-mode `010`) — explicitly distinguished from this
Release's own new opmode-`100`/ea-mode-`011` row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read32`/`am_memory_write32`/`read_address_register`/
`write_address_register` primitives, reused unchanged from AND's own
`handle_and_l_dn_pi` Postincrement write-direction finding. ADR-0007
is unaffected — one more row, decoded exactly like every other row.

## MILESTONE THIS RELEASE ESTABLISHES

OR's own Postincrement mechanism reaches 100% completion at `.L` size,
both directions — the SECOND of OR's own ten mechanisms fully closed
at `.L` size (byte/word wave still outstanding).

## What remains deferred

`OR.B/W (An)+,Dn` / `OR.B/W Dn,(An)+` (byte/word wave, both
directions); every other OR addressing-mode mechanism; EOR's own
`<ea>` support; every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support; JMP, JSR.
