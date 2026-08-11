# Technical Specification — BRA Semantics
Release: R0020_CPU_Program_Control_Bra

## Objective
Derive BRA's encoding and branch-target computation precisely, and
document the two genuinely new architectural facts this Release
introduces (a handler-level Memory read, a computed rather than fixed
pc update), per Manifest Sec 4.2.

## Encoding

Confirmed via direct fetch (Motorola/NXP-derived instruction-set
references), cross-checked against a second independent source:

```
BRA: 0110 0000 dddddddd   (top byte 0x60, condition field 0000 = "T")
```

`AM_CPU_OPCODE_BRA_MASK = 0xFF00`, `AM_CPU_OPCODE_BRA_MATCH = 0x6000`.
The mask fixes only the top byte, deliberately leaving the low byte
(the displacement field) fully wildcarded - this single table row
matches all 256 opcodes `0x6000`-`0x60FF`, decoded further inside
`handle_bra` itself.

## Displacement: byte form vs. word-extension form

If the opcode's own low byte (`dddddddd`) is nonzero, it IS the
signed 8-bit displacement - no extension word is read at all. If it
is exactly `0x00`, a 16-bit signed extension word immediately
following the opcode is read and used as the displacement instead.

**The base address the displacement is added to is always "the
address of the opcode word plus two" - regardless of which
displacement form is used.** Confirmed via direct fetch: "The value
of the program counter used in the calculation is the address of the
instruction word plus two." This is not obvious from the encoding
alone (one might assume the word-extension form's base should be
`opcode + 4`, past the extension word) - it is a specific documented
fact, verified rather than assumed, and is exactly why
`handle_bra` computes `base = cpu->pc + 2u` once, used identically by
both branches of the `if (disp_byte != 0u)` check.

Because BRA is **unconditional**, `cpu->pc` after execution is simply
`base + displacement` in both forms - there is no "the branch wasn't
taken, so pc must skip past however many bytes this instruction
occupied" case to reason about (that case exists for conditional Bcc,
correctly deferred to R0021).

## A displacement byte of 0x00 is never a literal zero displacement

Because `0x00` is reserved to mean "read the word extension instead,"
BRA's byte form can only encode displacements in `-128..-1` and
`+1..+127` - never exactly `0`. A target address equal to `base` (a
true zero displacement) can only be reached through the word-extension
form (`ext_word = 0x0000`). `test_bra_zero_byte_triggers_word_extension`
proves this precisely: it seeds the extension word with a value
(`+16`) that would produce a **different, observably wrong** result
(`base + 0 = base`) if `handle_bra` mistakenly treated the `0x00` byte
as a literal zero displacement instead of triggering the word read.

## CCR effects: none at all

Branch instructions read and write no condition code bit whatsoever -
confirmed directly, no boundary-matrix testing needed. This is a
different (and stronger) "no CCR effect" shape than any prior
instruction: NOP and `am_cpu_reset` also touch no flags, but for the
trivial reason that they do nothing meaningful to the CPU's
data state at all; BRA performs a real, observable effect (changing
`cpu->pc`) while still touching zero CCR bits.
`test_bra_does_not_modify_sr_at_all` asserts `cpu->sr` is
byte-identical before and after, a stronger check than the
per-bit-preservation checks every prior instruction's own CCR tests
used, since here EVERY bit (not just the system byte or X) must
survive untouched.

## No adjacency hazard

BSR lives at a structurally different top byte (`0x61`, condition
field `0001` = "F"'s slot - though BSR is its own mnemonic there, not
a "branch if false"). The fourteen real Bcc conditions live at
`0x62`-`0x6F`. All three are excluded purely by BRA's own `MASK`
fixing the top byte to `0x60` - no shared-opmode-style ambiguity the
way ADD/SUB/CMP/AND/OR/EOR's `<ea>`-field adjacency puzzles required.
`OPCODE_BSR_SHAPE` (`0x6100`), `OPCODE_BCC_LOWEST_SHAPE` (`0x6200`),
and `OPCODE_BCC_HIGHEST_SHAPE` (`0x6F00`) are this Release's own
proactively-created "future regression opcodes now real" targets for
R0021/R0022, the same pattern CMP.L (R0012) used for CMPA/CMPM before
those mnemonics existed.

## The first handler-level failure path in the project

Every prior handler was unconditionally successful once dispatched
(the opcode fetch in `am_cpu_execute_instruction` was the only place
that could fail, before any handler ever ran). `handle_bra` is the
first handler that can itself fail, when its own extension-word read
falls outside Memory's bounds. `test_bra_word_extension_read_failure_leaves_cpu_untouched`
places the opcode word at the last two legal bytes of the 1024-byte
interim backing store (address `0x3FE`), so its own extension word
would need to live at `0x400` - one byte past the end. This confirms
two things: `handle_bra` correctly propagates `am_memory_read16`'s own
`AM_ERROR_INVALID_ARGUMENT`, and `cpu` is left **completely**
unmodified (verified via a full `memcmp`, not just checking `pc`) -
the same non-partial-update discipline every prior rejection path
(unrecognized opcodes) has honored, now proven for a failure that
happens *after* a successful dispatch, not only before one.

## Displacement boundary values, independently verified

- Byte form: `+127` (`0x7F`, base + 127) and `-128` (`0x80`, base -
  128) are the largest and most negative legal byte displacements.
- Word form: `+32767` (`0x7FFF`) and `-32768` (`0x8000`) are the
  largest and most negative legal word displacements.
- The most-negative-word-displacement test necessarily starts from a
  small `pc` (to keep the opcode itself within the 1024-byte interim
  memory), so `base + (-32768)` underflows `uint32_t` and wraps to
  `0xFFFF8012` - genuine 32-bit modular arithmetic, the same
  wraparound a real 32-bit address bus would produce, not an artifact
  to special-case away. Documented explicitly in the test itself
  rather than avoided by picking a more "convenient" starting address
  that would hide the wraparound behavior.

## The two architectural facts, and why neither needs a new ADR

See the parent Release Document, Section 2, and `docs/README.md` for
the full reasoning on both: `handle_bra` calling `am_memory_read16`
itself (a second call site, not a second "caller" in ADR-0005's actual
sense), and `cpu->pc` being set to a computed value rather than
incremented by a fixed constant (instruction semantics, not a change
to `am_cpu_execute_instruction`'s own contract).

## What remains deferred

BSR (needs its own memory-write mechanism and real stack-pointer use -
deferred to its own Release); the fourteen conditional Bcc variants
(need CCR condition evaluation and a not-taken pc-advance rule -
deferred to R0021); DBcc, Scc, JMP, JSR, RTS, RTE; any
memory-addressing-mode form of anything; odd-`pc` Address Error
checking.
