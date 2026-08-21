# Technical Specification — CLR/NOT Memory-Form Semantics
Release: R0264_CPU_Clr_Not_Address

## Objective
Derive the encoding and CCR effects of `CLR.B/.W/.L <ea>` and
`NOT.B/.W/.L <ea>` across all seven legal data-alterable addressing
forms precisely enough to implement and test them without ambiguity,
per Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## Why CLR and NOT were batched together

Both mnemonics share an IDENTICAL addressing shape: same top-byte
distinction (`0100 0010` vs `0100 0110`), same size-field position,
same mode-field-only encoding (no separate source register anywhere),
same seven legal destination forms. The only genuine divergence is the
compute step itself (write a fixed zero vs. write the bitwise
complement of the read value) and, as a direct consequence, whether a
read's RESULT is ever used. Batching them mirrors the Release
Optimization Protocol's own "batch aggressively when a pattern is
proven" clause — the addressing computation itself is already fully
proven by ADD's/SUB's own R0059-R0122 memory-destination forms, reused
verbatim here with the separate-source-register field simply removed.

## Encoding: mode field substituted into the existing Dn-form base, no separate source register

CLR/NOT are pure single-operand instructions. The already-existing
Dn-form MATCH values (`0x4200`/`0x4240`/`0x4280` for CLR.B/W/L,
`0x4600`/`0x4640`/`0x4680` for NOT.B/W/L, from R0006/R0104) already fix
mode=000 in bits 5-3. Substituting the SAME +0x008-per-mode offset
ladder R0261's own MOVEA first established (the mode field occupies
the identical bit position, bits 5-3, in both instruction shapes)
gives every memory form directly:

```
CLR.B (An): MASK 0xFFF8, MATCH 0x4210   NOT.B (An): MASK 0xFFF8, MATCH 0x4610
(remaining six forms per mnemonic/size use the offset ladder: AI=+0x10,
PI=+0x18, PD=+0x20, DI=+0x28, IX=+0x30, then mode=111: AW=+0x38, AL=+0x39)
```

`MASK=0xFFFF` for the AW/AL forms, matching PEA's own R0021 precedent:
once mode=111 and the sub-mode is fixed, there is no separate register
field left anywhere in the opcode for a narrower mask to preserve —
unlike MOVEA's own `0xF1FF`, which still preserves a destination-An
field elsewhere in the opcode. CLR/NOT have no such second field.

## CCR: identical to the Dn forms, independently re-confirmed

Confirmed directly against Musashi's own `clr,{8,16,32},.,.` and
`not,{8,16,32},.,.` memory-form handlers, not assumed to transfer
automatically from the Dn forms. CLR: N=0, Z=1, V=0, C=0
unconditionally, at every size and destination kind. NOT: N/Z from the
complemented result, V=C=0. X unaffected by either mnemonic, matching
R0006's/R0104's own established convention.

## Architectural decision: CLR's own memory destination reads before it writes

This is the one genuinely new question this Release answers — no
prior single-operand memory-form Release (TST, Bit Manipulation) ever
introduced a DISPOSABLE read, since TST's own read is real work (it
computes flags from it) and BCHG's/BCLR's/BSET's own reads are real
work (they compute the new bit pattern from them). CLR's own memory
form is the first handler in this codebase's own history whose read
result is used for NOTHING at all.

Musashi's own `clr,N,.,.` memory-form handlers issue a bare
`m68ki_write_N(ea, 0)` with no preceding read - Musashi is a
functional-correctness core and does not model bus-cycle-level
quirks. Real MC68000 silicon, however, DOES perform a read cycle
before the write for CLR's own memory (not Dn) destination: this is a
well-documented microcode fact, since the CPU's internal modify-cycle
sequence is shared across every single-operand instruction in this
family (TST, NOT, NEG, CLR, and others all funnel through the same
read-modify-write microcode path), and CLR simply discards the read's
result rather than skipping the cycle entirely.

This has genuine historical significance for Amiga preservation
specifically, not just academic interest: clearing a memory-mapped
hardware register with `CLR.W $DFF0xx` (a real, historically common
pattern on Amiga hardware) can trigger that register's own read side
effects even though the programmer's intent was purely "write zero" -
a documented gotcha in 68000 systems-programming folklore, and exactly
the kind of hardware-faithful behavior the Manifest's own "Historical
Accuracy Over Convenience" priority (Sec 4.2) exists to preserve. Given
the Motorola manual's own status as Authorized Technical Ground Truth
(Sec 4.3.1) — outranking Musashi, which remains an approved secondary
cross-check reference only, never a primary source — this Release's
own CLR memory handlers deliberately issue a read (via the same
`am_memory_read8`/`16`/`32` already used for the address computation
itself, discarding the value) before the write.

CLR's own Dn form is correctly NOT changed to match this: register
reads have no observable side effect to model in this project's own
CPU state, and R0006's own bare-assignment handler already matches
Musashi exactly for that case - the divergence from Musashi is
specific to the memory-destination microcode path, not a blanket
policy change for the mnemonic.

## Known limitation: this claim is not currently empirically testable in isolation

This project's own `am_memory_read8`/`am_memory_write8` share an
IDENTICAL bounds check (`address >= AM_MEMORY_INTERIM_SIZE` for both).
This means a single out-of-range address fails identically whether the
implementation issues a genuine read-then-write or a bare write - both
would return `AM_ERROR_INVALID_ARGUMENT` and leave memory untouched,
with no way for a black-box test to distinguish "the read failed" from
"a hypothetical bare write would have failed at the same address
anyway." There is currently no memory-mapped I/O device model in this
codebase with distinguishable read-vs-write failure or side-effect
behavior (Amiga chipset register modeling remains future work per the
Manifest's own roadmap). The read-before-write claim is therefore a
SOURCE-LEVEL architectural guarantee — verifiable by reading
`handle_clr_b_ai`'s own body directly, where `am_memory_read8` is
called and its status checked before `am_memory_write8` is ever
reached — not something this Release's own test suite claims to prove
empirically. `test_clr_l_ai_read_failure_leaves_cpu_and_memory_
completely_unchanged` states this limitation explicitly in its own
check message rather than overclaiming what the test demonstrates.

## No pre-existing regression tests required updating

An exhaustive `grep` across the ENTIRE test tree for all forty-two of
this Release's own new MATCH values (`0x4210` through `0x46B9`,
enumerated fully before writing any code) found zero collisions with
any existing test's own literal opcode construction — a genuine
departure from R0261's/R0262's/R0263's own pattern, each of which
required tens of legacy regression-test updates. Two long-standing
tests specifically probe an ADJACENT but out-of-scope opcode: `test_
clr_l_does_not_misdecode_memory_destination_form` and its own NOT
counterpart construct `CLR.L`/`NOT.L` with mode field `001` (An-direct
addressing) — a mode that is NOT one of this Release's own seven new
forms, and remains permanently illegal for both mnemonics on real
hardware (CLR/NOT never support An as a destination, on any Motorola
silicon, since address registers cannot be cleared or complemented via
these instructions). Both tests continue to correctly assert
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`, unchanged - their own original
comment ("memory destination, mode field = 001 instead of 000") was
mildly imprecise (mode 001 is An-direct, not a memory destination at
all), but the test's own assertion remains correct regardless.
