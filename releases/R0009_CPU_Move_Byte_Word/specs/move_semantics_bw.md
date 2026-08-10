# Technical Specification — MOVE.B/W Dn,Dn Semantics
Release: R0009_CPU_Move_Byte_Word

## Objective
Define MOVE.B Dn,Dn and MOVE.W Dn,Dn's documented MC68000 behavior —
the ground truth this Release validates against, per Manifest Sec
4.3.1/20.2.

## Encoding

Reuses the general MOVE format already established in R0008's
`move_semantics.md`: `00 ss DDD ddd SSS sss`. Only the size field
differs from `.L`:

- **MOVE.B Dn,Dn**: size=`01` → top nibble `0x1`. **MATCH = `0x1000`,
  MASK = `0xF1F8`**.
- **MOVE.W Dn,Dn**: size=`11` → top nibble `0x3`. **MATCH = `0x3000`,
  MASK = `0xF1F8`**.

Verified: `MOVE.B D0,D1 = 0x1200` (`0x1200 & 0xF1F8 == 0x1000`),
`MOVE.W D0,D1 = 0x3200` (`0x3200 & 0xF1F8 == 0x3000`) — same arithmetic
method already validated for MOVEQ/CLR/NOT/SWAP/EXT/MOVE.L.

## Documented effect

**MOVE.B**: copies the low byte (bits 7-0) of the source data register
into the low byte of the destination data register. Bits 31-8 of the
destination survive completely untouched. **MOVE.W**: copies the low
word (bits 15-0); bits 31-16 of the destination survive untouched.
Neither form sign- or zero-extends its stored result — MOVE never
extends, unlike EXT (R0007). The source register's own upper bits
(24 for `.B`, 16 for `.W`) are stale, unrelated data and must not leak
into the copied value or into N/Z.

## Two-sided partial-width mechanics

This is the defining new correctness property of this Release,
combining two idioms EXT.W (R0007) already established individually:

1. **Source read, masked to width** — `cpu->d[reg_src] & 0x000000FFu`
   (`.B`) / `& 0x0000FFFFu` (`.W`) — discards the source's stale upper
   bits before they can influence anything.
2. **Destination write, masked-preserve** —
   `(cpu->d[reg_dst] & 0xFFFFFF00u) | byte_result` (`.B`) /
   `(cpu->d[reg_dst] & 0xFFFF0000u) | word_result` (`.W`) — the
   destination's own stale upper bits survive exactly.
3. **Flags, widen-for-flags-only** — the narrow value is widened via
   sign-extension (`(uint32_t)(int32_t)(int8_t)byte_result` /
   `(int16_t)word_result`) purely so `set_nz_flags`'s bit-31/zero test
   evaluates the narrow value's own sign/zero-ness — **the value
   actually stored in step 2 is never this widened value**, only the
   plain unmodified byte/word. This is the same idiom
   `handle_ext_w` uses for its flag computation, but critically NOT
   for its stored result (EXT.W's *stored* value is also not
   sign-extended, only its low word changes — the same non-extension
   discipline applies here for a different reason: MOVE is defined to
   never extend at all, at any size).

`tests/machine/test_cpu_move.c`'s
`test_move_{b,w}_n_reflects_{byte,word}_not_full_register` and its
mirror `_n_clear_despite_negative_looking_register` prove steps 1 and
3 together: a narrow slice that looks negative sets N even when the
rest of the register looks positive, and vice versa.
`test_move_{b,w}_preserves_destination_upper_bits` proves step 2.

## Condition codes

Identical shape to MOVE.L (R0008): N/Z reflect the moved value at its
own size, V/C always cleared, X unaffected.

## The two distinct adjacency facts (must not be conflated)

When destination mode is `001` instead of `000`:

- **`.W`**: legitimate **MOVEA.W** — a different mnemonic, no CCR
  effect at all. Same fact as `.L`'s MOVEA.L adjacency (R0008).
  Verified opcode: `0x3040`.
- **`.B`**: **no MOVEA.B exists on real MC68000 hardware** — address
  registers cannot hold byte-sized quantities (freshly verified via
  web search this session, against a description of MOVEA's
  restrictions). This bit pattern is a **reserved/illegal opcode**
  that would trap as an Illegal Instruction exception on real
  silicon — not a valid different instruction. Verified opcode:
  `0x1040`.

Both are correctly excluded by this Release's masks (destination mode
fixed at `000`) either way — this project's `AM_ERROR_OPCODE_NOT_IMPLEMENTED`
does not yet distinguish "genuinely illegal on real silicon" from "a
different, not-yet-implemented, valid instruction" (real Illegal
Instruction exception generation remains deferred, unchanged posture,
Manifest Sec 4.6, until exception handling itself is implemented) —
but the underlying hardware fact differs and is stated precisely here
rather than silently implying both cases are "the same kind of gap"
(Manifest Sec 4.2/20.2).

## No extension words

`pc` advances by exactly 2 for both forms.

## Execution time

Not modeled — same unconfirmed-and-explicitly-so posture as MOVE.L
(R0008); no code in this Release models timing regardless.
