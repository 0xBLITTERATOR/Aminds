# Technical Specification — ADD.L Dn,(d8,An,Xn) Semantics
Release: R0073_CPU_Add_Indexed_Write

## Objective
Derive `ADD.L Dn,(d8,An,Xn)`'s encoding as R0072's own write-direction
mirror. Like every prior ADD write direction, this is NOT a plain
write — it is a read-modify-write PLUS the brief-extension-word fetch
R0072 already established.

## Encoding

```
ADD.L Dn,(d8,An,Xn): 1101 SSS 110 110 AAA
                      <16-bit brief extension word>
```

## Same MASK shape, combining R0060's own opmode with R0072's own
ea-mode

`AM_CPU_OPCODE_ADD_L_DN_IX_MASK = 0xF1F8`. `AM_CPU_OPCODE_ADD_L_DN_IX_MATCH
= 0xD1B0` (opmode `110`, long `Dn,<ea>`, same as R0060; ea-mode `110`,
indexed, the identical `+0x20` step R0072 already used deriving
`0xD0B0` from `0xD090`). Verified via direct bit construction and
cross-checked against the cached Musashi opcode-table row (the general
`add 32 re .` catch-all, allowed-ea legend `A+-DXWL...` — the `X`
letter confirms `(d8,An,Xn)` as a legal destination class too).

## Three fallible Memory operations, mirroring R0070's own
Displacement-write finding structurally

The extension-word read (attempted FIRST, at `pc+2`), then the
destination read (at the three-term-sum effective address), then the
destination write (at that SAME address). On ANY of the three failing,
`cpu` is left completely unmodified and `pc` is NOT advanced. In this
project's own flat Memory model, the destination read and write share
one bounds check at one address, so a genuinely separate "read
succeeds, write fails" scenario does not exist — documented explicitly
via a dedicated test that confirms the success path instead.

## CCR

Identical formula to R0060's own finding, unaffected by the indexed
effective address — re-confirmed via a full four-quadrant boundary
matrix.

## No A7 exception on the base register (no auto-modify in either
direction). The index register can independently be A7

Re-confirmed via a dedicated test in both privilege modes, mirroring
R0072's own read-direction finding.

## PC advancement

`pc += 4` (opcode word + one 16-bit brief extension word), identical
to R0072's own read-direction finding.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/predecrement/displacement/indexed-read/Dn,Dn
rows (different ea-mode or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 71st consecutive
Release. `read_address_register` (R0025) is reused unchanged, now
combined with a read-modify-write AND a brief-extension-word fetch for
the first time — a data-flow-level composition of two already-proven
mechanisms (R0060's own read-modify-write shape, R0072's own
brief-extension-word-first ordering), not a new subsystem relationship
or dispatch shape.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Indexed mechanism is fully complete at
`.L` size, both directions — the FIFTH ADD addressing-mode mechanism
to reach full completion.

## What remains deferred

`ADD.B/W (d8,An,Xn),Dn`/`Dn,(d8,An,Xn)` (byte/word waves); every other
addressing mode for ADD (absolute short/long, PC-relative, immediate);
SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR.
