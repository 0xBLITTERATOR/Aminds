# Technical Specification — ADD.L Dn,(xxx).L Semantics
Release: R0079_CPU_Add_Absolute_Long_Write

## Objective
Derive `ADD.L Dn,(xxx).L`'s encoding as R0078's own write-direction
mirror, closing ADD's own Absolute Long mechanism completely at `.L`
size, both directions.

## Encoding

```
ADD.L Dn,(xxx).L: 1101 SSS 110 111 001
                   <32-bit absolute address, as two consecutive 16-bit extension words>
```

## Same MASK shape as R0078, opmode substitution only

`AM_CPU_OPCODE_ADD_L_DN_AL_MASK = 0xF1FF` (identical to R0078's own
mask, unchanged). `AM_CPU_OPCODE_ADD_L_DN_AL_MATCH = 0xD1B9` (from
R0078's own `0xD0B9`, the identical `+0x100` opmode step R0076 already
used deriving `0xD1B8` from `0xD0B8` — opmode `010` to `110`). Verified
via direct bit construction, and cross-checked against the cached
Musashi opcode-table row (the general `add 32 re .` catch-all,
allowed-ea legend includes `L` for absolute long as a legal
destination class).

## RE-VERIFIED, NOT ASSUMED: the MASK shape is unchanged between
directions, at this SECOND mode-111 sub-form

R0076 already established that ADD's own write-direction Absolute
Short needs no new MASK shape, unlike MOVE's own genuinely different
write-direction shape. This Release re-confirms the same holds at
Absolute Long: ADD's own opcode format has only ONE `<ea>` field plus
one Dn field, with opmode alone selecting direction — a property of
ADD's own encoding scheme in general, not specific to Absolute Short.

## Effective address: reused unchanged from R0078's own read-direction
formula

A single `am_memory_read32` call at `pc+2` forms the address directly
— no separate word-order assembly, no sign-extension, exactly as
R0078's own read direction established.

## Read-modify-write, plus the single-32-bit-address read

`<ea> = <ea> + Dn`, combining R0060's own read-modify-write shape with
R0078's own single-read, no-base-register ordering:

1. Read the 32-bit address at `pc+2` via one `am_memory_read32` call
   (first fallible operation).
2. Read the destination's own current 32-bit value at that address
   (second fallible operation).
3. Compute the sum and CCR flags.
4. Write the sum back to the SAME effective address (third fallible
   operation).
5. Advance `pc` by 6.

On ANY of the three fallible operations failing, `cpu` (including Dn,
which this direction never touches) is left completely unmodified and
`pc` is NOT advanced.

## RE-VERIFIED, NOT ASSUMED: THREE fallible operations, not MOVE's own
two

MOVE's own write direction (`handle_move_l_dn_al`, R0050) has only TWO
fallible operations (address word, then a plain write) because MOVE
never reads the destination's own old value — it is a pure overwrite.
ADD's own read-modify-write semantic (established since R0060) is what
adds the third operation here. The count of three matches R0076's own
Absolute-Short-write finding, but this was confirmed by combining
R0060's own shape with R0078's own address formula directly, not
assumed to transfer merely because both are mode-111 write directions.

## Source register: left unchanged

`Dn` is a pure source in this direction — Memory is the sole
destination, exactly as every prior ADD write-direction mechanism.

## NO SIGN-EXTENSION

Reused unchanged from R0078's own read-direction finding — the 32-bit
value read directly IS the address.

## CCR

Identical formula to R0060's own read-modify-write finding —
re-confirmed via a full four-quadrant boundary matrix.

## A7 aliasing: NOT APPLICABLE, same by-construction reason as R0078's
own read direction

No register operand whatsoever — confirmed via dedicated tests showing
every A register, including A7 (usp/ssp), is completely untouched.

## PC advancement

`pc += 6`, same as R0078's own read direction.

## No adjacency hazard

Re-confirmed against ADDA (different opmode), R0078's own new
read-direction row (same ea-mode/sub-mode, different opmode), R0076's
own `.W`-sibling write-direction row (different sub-mode), R0060's own
plain-indirect write row (different ea-mode), and `ADD.L Dn,Dn`
(R0010).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 78th consecutive
Release. ADR-0005 (CPU-Memory interaction) is unaffected — the same
`am_memory_read32`/`write32` primitives. ADR-0007 (opcode dispatch
table) is unaffected — one more row with its own MASK/MATCH pair.

## What remains deferred

`ADD.B/W (xxx).L,Dn` / `Dn,(xxx).L` (byte/word absolute-long waves,
pending confirmation of whether this is even a meaningfully distinct
wave, since Absolute Long's own addressing field is always 32-bit
regardless of operand size); PC-relative displacement/indexed,
immediate (the remaining three mode-111 sub-forms); every other
addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support;
every other non-MOVE instruction family's own addressing-mode support;
JMP, JSR.
