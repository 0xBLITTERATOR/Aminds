# Technical Specification — ADD.L (d16,An),Dn Semantics
Release: R0069_CPU_Add_Displacement

## Objective
Derive `ADD.L (d16,An),Dn`'s encoding as the FOURTH ADD addressing-mode
mechanism — Displacement — mirroring MOVE's own R0037 establishment
pattern, deliberately scoped to `.L` size, read direction only.

## Encoding

```
ADD.L (d16,An),Dn: 1101 DDD 010 101 AAA
                    <16-bit signed displacement extension word>
```

## Same MASK shape, ea-mode substitution

`AM_CPU_OPCODE_ADD_L_DI_DN_MASK = 0xF1F8`. `AM_CPU_OPCODE_ADD_L_DI_DN_MATCH
= 0xD0A8` (from R0059's own `0xD090`, changing ea-mode bits 5-3 from
`010` to `101` — a `+0x18` step, since the ea-mode field's own raw
contribution is `mode_value * 8`: mode 5 minus mode 2 is 3, times 8 is
0x18). Verified via direct bit construction, and cross-checked against
the cached Musashi opcode-table row (the general `add 32 er .`
catch-all, allowed-ea legend `A+-DXWLdxI` — the `D` letter confirms
`(d16,An)` as a legal source class).

## THE FIRST ADD MECHANISM WITH AN EXTENSION WORD

Every ADD mechanism reached so far (plain indirect, postincrement,
predecrement) had NO extension word — the effective address was always
computed directly from a register, and `pc` always advanced by exactly
2. Displacement introduces a 16-bit signed extension word (the
displacement itself), fetched at `pc+2` immediately following the
opcode word. `pc` now advances by 4.

## Effective address: reused unchanged from MOVE's own R0037 formula

`read_address_register(cpu, reg_an) + sign_extend(displacement)`. The
extension word is fetched via `am_memory_read16` at `cpu->pc + 2`
BEFORE the base register is read, so its own failure is detected first
— though the order does not affect the numeric result, since neither
operation depends on the other's output.

## Two fallible Memory operations — a genuinely new failure shape for
ADD

The extension-word read AND the effective-address read. On EITHER
failure, `cpu` is left completely unmodified and `pc` is NOT advanced
— even if the extension word was already read successfully. Nothing
commits until BOTH reads succeed. Mirrors MOVE's own R0037 finding
exactly, re-confirmed via two dedicated failure tests (one per fallible
read).

## CCR

Identical formula to R0059's own plain-indirect finding — re-confirmed
via a full four-quadrant boundary matrix, unaffected by the extension-
word-derived effective address.

## No A7 exception

Displacement addressing has NO auto-modify side effect at all —
neither the postincrement (R0065) nor the predecrement (R0068) A7
exception applies here, confirmed explicitly via dedicated A7-as-base
tests showing usp/ssp are read but never modified.

## PC advancement

`pc += 4` (opcode word + one 16-bit displacement extension word) — the
FIRST ADD mechanism to advance by more than 2.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/predecrement/Dn,Dn rows (different ea-mode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 66th consecutive
Release. `read_address_register` (R0025) is reused unchanged; the
extension-word-plus-effective-address computation shape is reused
unchanged from MOVE's own R0037 — a data-flow-level composition of
already-proven pieces (ADR-0005's own CPU-Memory interaction is
unaffected by a handler calling `am_memory_read16` then
`am_memory_read32`), not a new subsystem relationship or dispatch
shape.

## What remains deferred

`ADD.L Dn,(d16,An)` (the write-direction mirror, R0070+); ADD's own
byte/word displacement waves; every other addressing mode for ADD
(indexed, absolute short/long, PC-relative, immediate); SUB/CMP/AND/
OR/EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR.
