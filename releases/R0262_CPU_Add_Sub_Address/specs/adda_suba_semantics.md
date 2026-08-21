# Technical Specification — ADDA/SUBA Semantics
Release: R0262_CPU_Add_Sub_Address

## Objective
Derive the encoding and CCR effects of `ADDA.W/.L <ea>,An` and
`SUBA.W/.L <ea>,An` precisely enough to implement and test them
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Why ADDA and SUBA were batched together

Both mnemonics share an IDENTICAL shape: same opmode-based
distinguishing encoding, same "no CCR flags at all" behavior, same
source-sign-extension-not-result formula, same twelve-source-form
addressing surface already fully proven by ADD's/SUB's own
R0059-R0122 work. There is no genuinely new architectural question
that differs between them (unlike, say, ASL vs. ASR, which diverge in
their own V-flag treatment) - only the final operator (`+` vs. `-`)
differs. Batching them mirrors the Release Optimization Protocol's own
"batch aggressively when a pattern is proven" clause at full strength.

## Encoding: opmode field, distinct from every already-implemented row

ADDA lives under ADD's own already-frozen top nibble (`0xD`); SUBA
under SUB's own (`0x9`). Both are distinguished from their own
family's already-implemented rows by opmode field (bits 8-6): Dn-
destination forms use `000`(byte)/`001`(word)/`010`(long); memory-
destination forms use `100`(byte)/`101`(word)/`110`(long). ADDA/SUBA
use `011`(word)/`111`(long) - values neither family's own
R0059-R0122 releases ever touched. Re-confirmed by direct review of
every existing ADD/SUB constant before writing any code (not merely
trusted from the header's own prior "adjacency hazard already
excluded" comments, which already existed at nearly every ADD/SUB
definition site across R0059-R0122).

```
ADDA.W Dn,An: MASK 0xF1F8, MATCH 0xD0C0   ADDA.L Dn,An: MASK 0xF1F8, MATCH 0xD1C0
SUBA.W Dn,An: MASK 0xF1F8, MATCH 0x90C0   SUBA.L Dn,An: MASK 0xF1F8, MATCH 0x91C0
```

(remaining eleven source forms per mnemonic/size use the same +0x008
per-mode offset ladder R0261's own MOVEA already established.)

## CCR: no flags at all - independently re-confirmed, not assumed to transfer from MOVEA

Confirmed directly from Musashi's own `adda,16/32,.,d/a/.`/
`suba,16/32,.,d/a/.` handlers - each a bare `*r_dst =
MASK_OUT_ABOVE_32(*r_dst +/- src)`, zero `FLAG_*` writes. This is the
SAME shape MOVEA (R0261) already established, but this Release did
NOT simply assume it transfers - ADDA/SUBA are genuinely different
mnemonics that could plausibly have set flags the way ordinary ADD/SUB
do. The independent re-confirmation matters because CMPA (deliberately
excluded from this Release's own scope) turns out to be the exact
counter-example: it DOES set N/Z/V/C like ordinary CMP, confirmed via
Musashi's own `cmpa,16/32,.,.` handlers, proving "shares MOVEA's own
addressing pattern" does NOT imply "shares MOVEA's own CCR shape" -
each mnemonic's own flag behavior genuinely needed its own check.

Proven with a dedicated test per mnemonic using an operand pair that
WOULD set flags under the ordinary (non-address) sibling's own rule -
e.g. `ADDA.L`'s own test uses `A1 = 0xFFFFFFFF`, `D3 = 1` (would set Z
and C under ordinary ADD.L's own rule) and confirms every CCR bit is
left untouched.

## Sign-extension: the SOURCE, not the result - a genuine divergence from MOVEA

MOVEA.W's own word form sign-extends the MOVED VALUE itself, then
writes that sign-extended value as the ENTIRE new destination (An's
own prior value is discarded, never read). ADDA.W/SUBA.W are
different: they sign-extend ONLY THE SOURCE OPERAND, then combine it
with An's own EXISTING value via addition/subtraction - confirmed via
Musashi's own `MAKE_INT_16(src)` appearing INSIDE the arithmetic
expression (`*r_dst = MASK_OUT_ABOVE_32(*r_dst + MAKE_INT_16(src))`),
not applied to the already-computed sum. This is a genuine
accumulation: An's own prior value is a real operand that participates
in the computation, not a value about to be overwritten.

## Genuinely new correctness question: same register for postincrement source and accumulator destination

MOVEA never needed to answer "what if the source `(An)+`/`-(An)`
register and the destination An register are the SAME register?",
because MOVEA's own destination write never reads An's own PRIOR
value - the answer would have been trivially "doesn't matter, it gets
overwritten either way." ADDA/SUBA's own destination write GENUINELY
depends on An's own current value at the moment of the write, making
this a real, previously-unencountered question: for `ADDA.L
(A0)+,A0`, is the accumulator base the PRE-increment or POST-increment
value of A0?

Resolved by direct inspection of Musashi's own C code, not by
assumption: `adda,32,.,.`'s own body is
```c
uint src = M68KMAKE_GET_OPER_AY_32;
uint* r_dst = &AX;
*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
```
`M68KMAKE_GET_OPER_AY_32` both reads the memory value at the OLD
address AND performs the postincrement side effect (`AY += 4`) as an
inseparable part of computing `src` - this happens on the FIRST line,
fully completing (including the register mutation) before `src` is
even assigned. The SECOND line takes a pointer to `AX` (not yet
dereferenced). The THIRD line dereferences `*r_dst` for the first
time - by which point, if `AX` and `AY` are the same register, the
postincrement has already happened. C's own sequential statement
evaluation order makes this unambiguous, not a case of unspecified
evaluation order within a single expression.

This Release's own handlers were generated by mechanically
transforming R0261's own MOVEA handlers (substituting the final
overwrite for an accumulate), which ALREADY perform the postincrement
write before the destination write for unrelated reasons (matching
MOVE's/MOVEA's own established idiom). The resulting code therefore
already matches Musashi's own real-hardware ordering by construction -
confirmed, not merely assumed, by tracing through both independently
and finding them identical. Proven with a dedicated same-register test
per mnemonic (`ADDA.L (A0)+,A0` / `SUBA.L (A0)+,A0`-shaped), computing
the expected result using the POST-adjusted base explicitly, rather
than a value that would be ambiguous between the two possible
orderings.

## Fifty pre-existing regression tests updated, not deleted

`test_cpu_add.c` (25 tests) and `test_cpu_sub.c` (25 tests) each carry
tests dating back to their own mnemonic's original releases that
construct a literal ADDA/SUBA-shaped opcode and assert
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` - correct when written, since
ADDA/SUBA genuinely did not exist. Mirroring R0261's own precedent for
`test_cpu_move.c`, each was updated (not deleted) to assert `AM_OK`
and `cpu.pc == before.pc + 2u` (confirming genuine execution). Some of
`test_cpu_add.c`'s own affected tests are misleadingly named
"misdecode_movea" - a copy-paste naming artifact from when that file's
own test-writing convention borrowed from `test_cpu_move.c`'s own
naming scheme without renaming it - each was individually confirmed,
by reading its own opcode constant directly rather than trusting its
own function name, to genuinely construct an ADDA-shaped opcode before
being included in this Release's own update.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for all forty-eight of this
Release's own new MATCH values before writing any code.
