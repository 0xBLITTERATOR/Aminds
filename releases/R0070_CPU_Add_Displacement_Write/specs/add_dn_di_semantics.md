# Technical Specification — ADD.L Dn,(d16,An) Semantics
Release: R0070_CPU_Add_Displacement_Write

## Objective
Derive `ADD.L Dn,(d16,An)`'s encoding as R0069's own write-direction
mirror. Like every prior ADD write direction, this is NOT a plain
write — it is a read-modify-write PLUS the extension-word fetch R0069
already established.

## Encoding

```
ADD.L Dn,(d16,An): 1101 SSS 110 101 AAA
                    <16-bit signed displacement extension word>
```

## Same MASK shape, combining R0060's own opmode with R0069's own
ea-mode

`AM_CPU_OPCODE_ADD_L_DN_DI_MASK = 0xF1F8`. `AM_CPU_OPCODE_ADD_L_DN_DI_MATCH
= 0xD1A8` (opmode `110`, long `Dn,<ea>`, same as R0060; ea-mode `101`,
displacement, the identical `+0x18` step R0069 already used deriving
`0xD0A8` from `0xD090`). Verified via direct bit construction and
cross-checked against the cached Musashi opcode-table row (the general
`add 32 re .` catch-all, allowed-ea legend `A+-DXWL...` — the `D`
letter confirms `(d16,An)` as a legal destination class too).

## Three fallible Memory operations — a genuinely new count for ADD

The extension-word read (attempted FIRST, at `pc+2`), then the
destination read (at the extension-word-derived effective address),
then the destination write (at that SAME address). On ANY of the
three failing, `cpu` is left completely unmodified and `pc` is NOT
advanced — nothing commits until ALL THREE succeed. In this project's
own flat Memory model, the destination read and write share one
bounds check at one address, so a genuinely separate "read succeeds,
write fails" scenario does not exist — documented explicitly via a
dedicated test that confirms the success path instead, mirroring
R0060's/R0064's/R0067's own equivalent finding.

## CCR

Identical formula to R0060's own finding, unaffected by the
extension-word-derived address — re-confirmed via a full four-quadrant
boundary matrix.

## No A7 exception

Displacement addressing has no auto-modify side effect in either
direction.

## PC advancement

`pc += 4` (opcode word + one 16-bit displacement extension word),
identical to R0069's own read-direction finding.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/predecrement/displacement-read/Dn,Dn rows
(different ea-mode or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 67th consecutive
Release. `read_address_register` (R0025) is reused unchanged, now
combined with a read-modify-write AND an extension-word fetch for the
first time — a data-flow-level composition of two already-proven
mechanisms (R0060's own read-modify-write shape, R0069's own
extension-word-first ordering), not a new subsystem relationship or
dispatch shape.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Displacement mechanism is fully complete
at `.L` size, both directions — the FOURTH ADD addressing-mode
mechanism to reach full completion.

## What remains deferred

`ADD.B/W (d16,An),Dn`/`Dn,(d16,An)` (byte/word waves); every other
addressing mode for ADD (indexed, absolute short/long, PC-relative,
immediate); SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR.
