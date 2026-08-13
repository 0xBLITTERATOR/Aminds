# Technical Specification — ADD.L Dn,(xxx).W Semantics
Release: R0076_CPU_Add_Absolute_Short_Write

## Objective
Derive `ADD.L Dn,(xxx).W`'s encoding as R0075's own write-direction
mirror, closing ADD's own Absolute Short mechanism completely at `.L`
size, both directions.

## Encoding

```
ADD.L Dn,(xxx).W: 1101 SSS 110 111 000
                   <16-bit extension word, sign-extended to the address>
```

## Same MASK shape as R0075, opmode substitution only

`AM_CPU_OPCODE_ADD_L_DN_AW_MASK = 0xF1FF` (identical to R0075's own
mask, unchanged). `AM_CPU_OPCODE_ADD_L_DN_AW_MATCH = 0xD1B8` (from
R0075's own `0xD0B8`, the identical `+0x100` opmode step R0060 first
used deriving `0xD190` from `0xD090` — opmode `010` to `110`).
Verified via direct bit construction, and cross-checked against the
cached Musashi opcode-table row (the general `add 32 re .` catch-all,
allowed-ea legend includes `W` for absolute short as a legal
destination class).

## RE-VERIFIED, NOT ASSUMED: unlike MOVE's own write direction, no new
MASK shape is needed here

MOVE's own write-direction Absolute Short (`AM_CPU_OPCODE_MOVE_L_DN_AW_MASK
= 0xFFF8`) needed a completely different mask from MOVE's own read
direction, because MOVE's own opcode format packs TWO independent
addressing fields (source mode/register AND destination mode/register)
into one opcode word — Dn-as-source and absolute-short-as-destination
occupy structurally different bit positions than MOVE's own read
direction's own field assignment. ADD has no such second field: Dn
always lives in bits 11-9 and `<ea>` always lives in bits 5-3/2-0, in
EITHER direction — only the opmode field (bits 8-6) changes to select
direction. This is the exact same pattern R0060/R0067/R0070/R0073
already established for every prior ADD mechanism, now re-confirmed
(not assumed) to hold for mode 111 too.

## Effective address: reused unchanged from R0075's own read-direction
formula

`address = sign_extend_16_to_32(extension_word)` — no base register,
no index register, no register read at all for the address
computation, exactly as R0075's own read direction established.

## Read-modify-write, plus the extension-word fetch

`<ea> = <ea> + Dn`, combining R0060's own read-modify-write shape with
R0075's own extension-word-first, no-base-register ordering:

1. Read the 16-bit extension word at `pc+2` (first fallible operation).
2. Compute the effective address by sign-extending it.
3. Read the destination's own current 32-bit value at that address
   (second fallible operation).
4. Compute the sum and CCR flags.
5. Write the sum back to the SAME effective address (third fallible
   operation).
6. Advance `pc` by 4.

On ANY of the three fallible operations failing, `cpu` (including Dn,
which this direction never touches) is left completely unmodified and
`pc` is NOT advanced.

## Source register: left unchanged

`Dn` is a pure source in this direction — Memory is the sole
destination, exactly as every prior ADD write-direction mechanism
(R0060/R0064/R0067/R0070/R0073) already established.

## CCR

Identical formula to R0060's own read-modify-write finding —
re-confirmed via a full four-quadrant boundary matrix.

## A7 aliasing: NOT APPLICABLE, same THIRD reason as R0075's own read
direction

No register operand whatsoever, not even as a destination base -
confirmed via dedicated tests showing every A register, including A7
(usp/ssp), is completely untouched.

## PC advancement

`pc += 4`, same as R0075's own read direction.

## No adjacency hazard

Re-confirmed against ADDA (different opmode), R0075's own new
read-direction row (same ea-mode/sub-mode, different opmode), and
every other ADD write-direction sibling (`ADD.L Dn,(An)` R0060,
`ADD.L Dn,(An)+` R0064, `ADD.L Dn,-(An)` R0067, `ADD.L Dn,(d16,An)`
R0070, `ADD.L Dn,(d8,An,Xn)` R0073) plus `ADD.L Dn,Dn` (R0010).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 75th consecutive
Release. ADR-0005 (CPU-Memory interaction) is unaffected — the same
`am_memory_read16`/`read32`/`write32` primitives. ADR-0007 (opcode
dispatch table) is unaffected — one more row with its own MASK/MATCH
pair.

## What remains deferred

`ADD.B/W (xxx).W,Dn` / `Dn,(xxx).W` (byte/word absolute-short waves);
absolute long, PC-relative displacement/indexed, immediate (the
remaining four mode-111 sub-forms); every other addressing mode for
ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR.
