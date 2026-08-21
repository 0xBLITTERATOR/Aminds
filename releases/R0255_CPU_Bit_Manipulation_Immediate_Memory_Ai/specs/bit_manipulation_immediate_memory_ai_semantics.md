# Technical Specification — BTST/BCHG/BCLR/BSET #<data>,(An) Semantics
Release: R0255_CPU_Bit_Manipulation_Immediate_Memory_Ai

## Objective
Derive `BTST`/`BCHG`/`BCLR`/`BSET #<data>,(An)`'s encoding and CCR
effects precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience"), for the immediate bit-number, Address Register
Indirect destination form.

## Encoding

```
BTST #<data>,(An): 0000 1000 00 010 rrr
BCHG #<data>,(An): 0000 1000 01 010 rrr
BCLR #<data>,(An): 0000 1000 10 010 rrr
BSET #<data>,(An): 0000 1000 11 010 rrr
```

Identical to R0244's own Dn-form fixed `0000 1000` pattern (bits
15-8 - no bit-number-source register field exists for the immediate
form at all, unlike the register form R0243/R0253 established), with
the mode field (bits 5-3) now `010` (Address Register Indirect)
instead of `000` (Dn).

`AM_CPU_OPCODE_BTST_IMM_AI_MASK = 0xFFF8`,
`AM_CPU_OPCODE_BTST_IMM_AI_MATCH = 0x0810` (R0244's own
`BTST_IMM_DN_MATCH = 0x0800`, with the mode field bits `010` ORed in:
`0x0800 | 0x0010 = 0x0810`).
`AM_CPU_OPCODE_BCHG_IMM_AI_MATCH = 0x0850` (`0x0840 | 0x0010`).
`AM_CPU_OPCODE_BCLR_IMM_AI_MATCH = 0x0890` (`0x0880 | 0x0010`).
`AM_CPU_OPCODE_BSET_IMM_AI_MATCH = 0x08D0` (`0x08C0 | 0x0010`).

`MASK = 0xFFF8` - the SAME mask R0244's own Dn form used (only the
destination register field, `rrr`, is wildcarded - here holding `An`
instead of `Dn`).

## GENUINELY NEW: two extension words, in a specific order

Re-derived directly from Musashi's own `btst,8,s`/`bchg,8,s`/
`bclr,8,s`/`bset,8,s` reference handlers:

```c
uint bit = OPER_I_8() & 7;                       /* bit-number word read FIRST */
FLAG_Z = M68KMAKE_GET_OPER_AY_8 & (1 << bit);    /* <ea> computed and read SECOND */
```

`OPER_I_8()` reads the bit-number extension word BEFORE
`M68KMAKE_GET_OPER_AY_8` computes the `<ea>` and reads the operand, in
every one of the four handlers - standard MC68000 convention: the
instruction's own immediate data always immediately follows the
opcode word, before any addressing-mode extension words.

## AI's own degenerate case: the ordering question stays unobserved

For the AI submode specifically, `M68KMAKE_GET_OPER_AY_8` needs no
extension word of its own (matching R0253's own AI finding - the
address comes directly from `An`). This means the total extension-word
count for this Release's own four handlers is exactly ONE (the
bit-number word), giving `pc += 4` - the SAME advancement R0244's own
Dn form already used.

This is a coincidence of AI's own addressing simplicity, NOT
independent proof that the two-extension-word ORDER (bit-number word
before addressing word) is correctly implemented - since AI never
exercises a SECOND extension word at all, this Release cannot
distinguish "the implementation reads the bit-number word first, as
required" from "the implementation would have gotten the order backward
if a second extension word existed." That distinction only becomes
observable once a submode with its own extension word (Displacement,
Indexed, Absolute Short, Absolute Long) is implemented - explicitly
deferred to a future Release rather than assumed correct by
extrapolation from AI's own degenerate case, matching this project's
own "re-derive, don't assume" discipline.

## GENUINELY NEW: two independent fallible steps

Unlike the register-bit-number AI form (R0253), which has exactly ONE
fallible Memory operation (the destination byte access), this
Release's own four handlers have TWO INDEPENDENT fallible reads:

1. The bit-number extension-word read, at `pc + 2`. If this fails, the
   cpu is left completely untouched - the destination address is never
   even computed, since `reg_an` extraction from the opcode word alone
   does not require reading `An`'s own value until AFTER the extension
   word succeeds (in the actual handler implementation, `read_address_
   register` is called after the extension-word read, matching
   Musashi's own read-immediate-before-<ea> ordering).
2. The destination byte read (and, for BCHG/BCLR/BSET, write), at the
   address computed from `An`. This can fail SEPARATELY, even when the
   extension-word read already succeeded.

Proven with two dedicated tests per mnemonic: one placing the opcode
word near `AM_MEMORY_INTERIM_SIZE`'s own boundary so the extension-word
read itself fails (with `An` deliberately holding a VALID address, to
prove the extension-word failure is what is being exercised, not a
downstream one); one placing the opcode word at a normal address with
a valid extension word, but `An` holding an INVALID address, so the
destination read fails instead. The two tests together positively
distinguish the two failure points from each other.

## Bit number remains modulo 8; Z, N/V/C unchanged from R0253's own establishment

Re-confirmed unchanged: the destination is still always a single byte
in memory; Z is set from the tested bit's own PRE-modification value;
N/V/C are unaffected.

## No new addressing mechanism

The address itself is computed via `read_address_register` alone, no
extension word of its own - identical to R0253's own AI finding.

## Non-collision, against both prior forms

Confirmed by dedicated regressions per mnemonic: the register-bit-
number AI form's own real opcode (bit 8 = 1, R0253) still decodes
through its own handler (verified by observing `pc` advances by only
2, not 4 - a direct, unambiguous signal that the immediate form's own
handler was NOT invoked); the Dn-destination immediate form's own real
opcode (mode = 000, R0244) still decodes through its own handler
(verified by observing the operation affects `D0` and not Memory, even
when `A0` deliberately holds an invalid address that would fail if the
AI handler were wrongly invoked instead).

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0x0810`/`0x0850`/
`0x0890`/`0x08D0` before writing any code.

## What remains deferred

The remaining six Memory `<ea>` submodes for the immediate-bit-number
form (Post-Increment, Pre-Decrement, Displacement, Indexed, Absolute
Short/Long) - DI/IX/AW/AL specifically will be the first to actually
exercise the two-extension-word ordering. BTST's own PC-relative
control addressing.
