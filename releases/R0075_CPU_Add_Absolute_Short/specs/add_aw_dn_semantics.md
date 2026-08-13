# Technical Specification — ADD.L (xxx).W,Dn Semantics
Release: R0075_CPU_Add_Absolute_Short

## Objective
Derive `ADD.L (xxx).W,Dn`'s encoding as the SIXTH ADD addressing-mode
mechanism — Absolute Short — mirroring MOVE's own R0045 establishment
pattern, deliberately scoped to `.L` size, read direction only. This
is the FIRST ADD mechanism living in MC68000 addressing mode 111 (the
"extended" mode).

## Encoding

```
ADD.L (xxx).W,Dn: 1101 DDD 010 111 000
                   <16-bit extension word, sign-extended to the address>
```

## A NEW MASK SHAPE: mode 111's own register field is a fixed sub-mode
selector, not a wildcarded register

Every ADD mechanism reached so far (ea-mode 010 through 110) always
wildcarded its own low 3 bits (the An/Xn register field), giving MASK
`0xF1F8` uniformly, with the ea-mode field's own raw contribution
being `mode_value * 8`. Mode 111 breaks this pattern: its own low 3
bits are a FIXED SUB-MODE SELECTOR (`000` = absolute short, `001` =
absolute long, `010`/`011` = PC-relative forms, `100` = immediate) —
re-verified fresh via direct inspection of MOVE's own R0045 finding
(`AM_CPU_OPCODE_MOVE_L_AW_DN_MASK = 0xF1FF`, `MATCH = 0x2038`) rather
than assumed to transfer merely because both are ADD/MOVE.

`AM_CPU_OPCODE_ADD_L_AW_DN_MASK = 0xF1FF` (not `0xF1F8` — the low 3
bits are now FIXED, distinguishing this sub-form from absolute
long/PC-relative/immediate, all of which share the same mode-111 top
bits; the opmode field bits 8-6 and the destination register field
bits 11-9 remain wildcarded, exactly as MOVE's own R0045 finding
established). `AM_CPU_OPCODE_ADD_L_AW_DN_MATCH = 0xD0B8` (opmode
`010`, long `<ea>,Dn`, same as R0059, combined with ea-mode `111` and
sub-mode `000`). Verified via direct bit construction and cross-
checked against the cached Musashi opcode-table row (the general
`add 32 er .` catch-all, allowed-ea legend `A+-DXWLdxI` — the `W`
letter confirms absolute short as a legal source class, no dedicated
named row needed).

## Effective address: reused unchanged from MOVE's own R0045 formula,
with no base register at all

`address = sign_extend_16_to_32(extension_word)` — the extension word
itself, sign-extended, directly IS the effective address. No base
register read, no index register read — the first ADD addressing-mode
handler with zero register reads for its own address computation, a
genuinely different shape from every mode-2-through-6 mechanism
(which always used An as a base).

## Two fallible Memory operations, reapplying R0069's own two-step
discipline unchanged

The extension-word read (at `pc+2`) AND the effective-address read.
On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced — even if the extension word was already read successfully.
Nothing commits until BOTH reads succeed.

## Sign-extension: the defining real-hardware fact of Absolute Short

An extension word with its own top bit set (e.g. `0x8000`)
sign-extends to a HIGH 32-bit address (`0xFFFF8000`), not a low one —
confirmed via a directed failure test, since `0xFFFF8000` is far
outside this project's own 1024-byte interim Memory.

## CCR

Identical formula to R0059's own plain-indirect finding — re-confirmed
via a full four-quadrant boundary matrix, unaffected by the
extension-word-derived effective address.

## A7 aliasing: NOT APPLICABLE, a THIRD distinct reason

Absolute Short has NO register operand whatsoever — not even as an
index. This is genuinely different from displacement/indexed's own
"no auto-modify arithmetic" reason (R0071/R0074): here there is no
register read at all, confirmed explicitly via dedicated tests showing
every A register, including A7 (usp/ssp in both privilege modes), is
completely untouched.

## PC advancement

`pc += 4` (opcode word + one 16-bit extension word) — the same
one-extension-word shape as Displacement's own `.L` form (R0069),
reapplied here with no register-addend term.

## No adjacency hazard: ADD's own FIRST SIX-sibling non-collision proof

Re-confirmed against ADDA (different opmode) and ALL FIVE of ADD's own
already-frozen ea-mode siblings (plain indirect R0059, postincrement
R0063, predecrement R0066, displacement R0069, indexed R0072) plus
`ADD.L Dn,Dn` (R0010, mode 000) — six distinct sibling shapes in
total, none of which collide with this Release's own new
ea-mode-111/sub-mode-000 row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 74th consecutive
Release. ADR-0005 (CPU-Memory interaction) is unaffected — the same
`am_memory_read16`/`read32` primitives. ADR-0007 (opcode dispatch
table) is unaffected — one more row with its own MASK/MATCH pair; a
mode whose own low 3 bits happen to be fixed rather than wildcarded is
still exactly one row, decoded exactly like every other row.

## What remains deferred

`ADD.L Dn,(xxx).W` (the write-direction mirror, next Release); ADD's
own byte/word absolute-short waves; absolute long, PC-relative
displacement/indexed, immediate (the remaining four mode-111
sub-forms); every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's
own `<ea>` support; every other non-MOVE instruction family's own
addressing-mode support; JMP, JSR.
