# Technical Specification — OR.L Dn,(An) Semantics
Release: R0178_CPU_Or_Address_Register_Indirect_Write

## Objective
Derive `OR.L Dn,(An)`'s encoding as the write-direction mirror of
`OR.L (An),Dn` (R0177), mirroring AND's own R0145/ADD's own R0060/
SUB's own R0088 establishment pattern.

## Encoding

```
OR.L Dn,(An): 1000 SSS 100 010 DDD
```

## MATCH derivation

`AM_CPU_OPCODE_OR_L_DN_AI_MASK = 0xF1F8` (identical to R0177's own
mask). `MATCH = 0x8190`, from OR.L (An),Dn's own R0177 `0x8090` via
the same `+0x100` read-to-write opmode step (opmode `000` → `100`)
AND's own R0144→R0145 (`0xC090` → `0xC190`) used — re-derived fresh
from OR's own actual R0177 value.

## Read-modify-write ordering: reused directly from AND's own R0145
finding

Confirmed by direct inspection of AND's own `handle_and_l_dn_ai`: read
the OLD value at `<ea>` first, compute `Dn | old_value`, THEN write
the result back to the SAME address. If either operation fails, `Dn`
itself remains completely untouched (the destination write failing
must not have already mutated `Dn`). This is the first genuine
implementation spot-check of OR's own read-modify-write shape, already
pre-confirmed via Musashi at R0124's own Gate 0 (`res = DX |
m68ki_read_32(ea); ... m68ki_write_32(ea, res)`).

## Fallible-operation count

TWO fallible Memory operations (destination read, destination write;
no extension word at this mechanism), reused from AND's own R0145
finding.

## CCR

OR.L (An),Dn's own R0177 formula reused unchanged (N/Z from result,
V/C unconditionally cleared, X never touched).

## A7 aliasing: NOT APPLICABLE

At Address Register Indirect (no auto-modify, regardless of
direction) — re-confirmed for the WRITE direction too, not assumed to
transfer automatically from R0177's own source-role finding. A7
remains applicable at the DESTINATION role, tested explicitly in both
privilege modes.

## PC advancement

`pc += 2` (no extension word).

## The "shared bounds check" finding

In this project's own flat Memory model, read and write at the
identical address share one bounds check, so
`write_failure_leaves_cpu_and_memory_completely_unchanged` tests
always confirm the documented SUCCESS path instead (a successful
destination read always implies a successful destination write) —
reused from AND's own R0145/ADD's own R0060 finding.

## No adjacency hazard

Confirmed against `OR.L (An),Dn` (R0177, opmode `000`), `OR.L Dn,Dn`
(R0016, mode `000`), and DIVU.W's own opmode-011 shape.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read32`/`am_memory_write32`/`read_address_register`
primitives, reused unchanged from ADD's own R0060/SUB's own R0088
write-direction Address Register Indirect finding. ADR-0007 is
unaffected — one more row, decoded exactly like every other row.

## MILESTONE THIS RELEASE ESTABLISHES

OR's own Address Register Indirect mechanism reaches 100% completion
at `.L` size, both directions — the FIRST of OR's own ten
addressing-mode mechanisms to reach that full state.

## What remains deferred

`OR.B/W Dn,(An)` (byte/word write wave); every other OR addressing-
mode mechanism; EOR's own `<ea>` support; every other non-MOVE/non-
ADD/non-SUB/non-CMP/non-AND instruction family's own addressing-mode
support; JMP, JSR.
