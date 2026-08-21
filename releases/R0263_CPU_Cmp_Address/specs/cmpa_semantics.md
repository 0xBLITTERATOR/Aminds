# Technical Specification — CMPA Semantics
Release: R0263_CPU_Cmp_Address

## Objective
Derive the encoding and CCR effects of `CMPA.W/.L <ea>,An` precisely
enough to implement and test it without ambiguity, per Manifest Sec
4.2 ("Historical Accuracy Over Convenience").

## Why CMPA was deferred from R0262 rather than batched with ADDA/SUBA

R0262 batched ADDA and SUBA because they shared an IDENTICAL shape
down to the CCR behavior (no flags at all). CMPA shares the encoding
and addressing-fetch shape but NOT the CCR shape - it sets N/Z/V/C
like ordinary CMP. Conflating a no-flags mnemonic pair with a
flags-setting mnemonic in the same Release would have either forced an
awkward per-mnemonic branch in an otherwise-uniform batch, or risked
CMPA's own CCR question being under-examined because ADDA's/SUBA's own
answer was already "nothing to do." Keeping CMPA as its own Release
lets its own genuinely different CCR derivation get the same dedicated
attention ADDA's/SUBA's own no-flags claim received in R0262.

## Encoding: opmode field, the SAME two values ADDA/SUBA already proved collision-free

CMPA lives under CMP's own already-frozen top nibble (`0xB`). It is
distinguished from CMP's own Dn-destination rows (opmode
`000`/`001`/`010` for byte/word/long) and from CMPM's own fixed
predecrement-both-operands shape (opmode `001`, ea-mode field forced
to `001` - a structurally distinct encoding not reachable through this
Release's own general `<ea>` field) by opmode `011`(word)/`111`(long) -
the identical two opmode values R0262 already proved collision-free
against ADD's/SUB's own families. CMPM does not exist in this codebase
yet (confirmed via grep for `AM_CPU_OPCODE_CMPM_*` before writing this
block) - ruled out here only as a FUTURE non-collision.

```
CMPA.W Dn,An: MASK 0xF1F8, MATCH 0xB0C0   CMPA.L Dn,An: MASK 0xF1F8, MATCH 0xB1C0
```

(remaining eleven source forms use the same +0x008 per-mode offset
ladder R0261's own MOVEA and R0262's own ADDA/SUBA already
established.)

## CCR: CMPA DOES set flags - the genuine divergence from ADDA/SUBA

Confirmed directly from Musashi's own `cmpa,16/32,.,.` handlers, which
compute `res = dst - src` and set N/Z/V/C through the SAME 32-bit SUB
flag formulas `handle_cmp_l_dn_dn` (R0015) already uses. X is
explicitly NOT touched, matching every CMP handler's own established
convention. This was independently re-confirmed against Musashi
rather than assumed to transfer from ADDA/SUBA's own no-flags shape -
R0262's own spec already predicted this exact divergence and named
CMPA as its own counter-example, so this Release's own job was to
verify that prediction, not merely restate it.

Proven with a dedicated test per size using CMP's own already-
established V-flag boundary (`An = 0x7FFFFFFF`, source = -1, giving
`0x80000000`: V=1, C=1, N=1), demonstrating CMPA reuses CMP's own
formula verbatim rather than inventing a new one.

## Genuinely new confirmation: word-form flags computed at FULL 32-BIT width, not 16-bit

No prior Release (MOVEA, ADDA, SUBA) ever combined a partial-width
source with a full-width flag computation in the same handler - MOVEA
sign-extends the moved value and overwrites (no flags at all); ADDA/
SUBA sign-extend the source and accumulate (no flags at all). CMPA.W
is the FIRST handler in this codebase's own history that must decide:
when the word form's source is sign-extended to 32 bits and compared
against the full 32-bit An, are the resulting N/Z/V/C flags computed
at 32-bit width (using bit 31 as the sign/carry boundary) or at 16-bit
width (using bit 15, the way `CMP.W Dn,Dn` computes flags from its own
16-bit operand)?

Resolved by direct inspection of Musashi's own C code: `cmpa,16,.,.`'s
own body is
```c
sint src = MAKE_INT_16(M68KMAKE_GET_OPER_AY_16);
sint bound = MAKE_INT_32(AX);
sint res = bound - src;
m68ki_cpu.n_flag = NFLAG_32(res);
m68ki_cpu.not_z_flag = MASK_OUT_ABOVE_32(res);
m68ki_cpu.v_flag = VFLAG_SUB_32(src, bound, res);
m68ki_cpu.c_flag = CFLAG_SUB_32(src, bound, res);
```
`src` is sign-extended to a full 32-bit signed value FIRST, then
compared against the FULL 32-bit `AX` - every flag macro used is the
`_32` variant, not a `_16` one, even in the word-form handler. There is
no 16-bit-width flag computation anywhere in this codepath.

This matters concretely: an An value like `0x00020000` (upper word
nonzero) compared against a small positive word source `0x0001` gives
a completely different N/C outcome depending on which width is used -
the correct 32-bit computation gives N=0, C=0 (`0x00020000 -
0x00000001` is a perfectly ordinary positive difference), while a
WRONG 16-bit-only computation using only An's own low word (`0x0000`
vs `0x0001`) would give N=1, C=1 (an artificial borrow that has nothing
to do with the real 32-bit values involved). This codebase's own
handlers always read the FULL `An` via `read_address_register` and
sign-extend the source to a full `uint32_t` before subtracting, so
this wrong shortcut is structurally impossible to take by accident -
but it is exactly the kind of question a mechanical "looks like
CMP.W" assumption could get wrong, which is why it is proven with a
dedicated test rather than left implicit.

## Sign-extension / no-writeback

The word form sign-extends ONLY the SOURCE operand (identical to
ADDA's/SUBA's own shape, confirmed via Musashi's own `MAKE_INT_16(src)`
appearing before the subtraction), but unlike ADDA/SUBA the computed
difference is NEVER stored - An itself is left completely unmodified,
the same "compute for flags only, discard the result" discipline
`handle_cmp_l_dn_dn` already established for register-direct CMP.
Proven with a dedicated test per size confirming An is byte-for-byte
identical before and after execution, even for an operand pair whose
difference is nonzero (ruling out "coincidentally unchanged because the
difference happened to be zero" as an explanation).

## Same-register ordering: reused, not re-derived, from R0262's own answer

`CMPA.W (A3)+,A3`'s own correctness depends on the same question R0262
already answered for ADDA/SUBA: does the comparison use the PRE- or
POST-adjusted value of the destination register when source and
destination coincide? Since CMPA's own handlers were generated by
mechanically transforming R0262's own ADDA handlers (replacing the
accumulate-and-write with a compute-and-discard), the postincrement
write already happens before the destination register is read, by
construction - the same ordering Musashi's own evaluation order
establishes. Proven with a dedicated test using operand values chosen
so the two possible orderings would produce DIFFERENT C-flag outcomes
(`A3 = 0x300`, source word `= 0x301`: the correct post-adjusted base
`0x302` gives no borrow, while a wrong pre-adjusted base `0x300` would
incorrectly signal one), not values where both orderings coincide.

## Thirty-four pre-existing regression tests updated across TWO files - wider than Gate 0 predicted

`test_cpu_cmp.c` (12 tests) construct a literal CMPA-shaped opcode and
assert `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - correct when written. Gate 0
research correctly predicted this file would need updating. What Gate
0 did NOT surface is that `test_cpu_eor.c` ALSO carries 22 such tests
(one per EOR.B/W/L destination addressing form), each proactively
re-confirming CMPA's own exclusion at that specific `<ea>` shape - a
discipline EOR's own release history (R0017-R0224) applied far more
thoroughly than CMP's own history did. This was discovered only when
the first `verify` run, after fixing `test_cpu_cmp.c`, still failed:
checking the failure output's own file attribution (rather than
assuming the fix was complete) revealed `test_cpu_eor.c`'s own 22
failures. Both files' tests were updated (not deleted), mirroring
R0261's/R0262's own precedent: `AM_OK` returned, `pc` advances by
exactly 2, and since every affected test's fixed opcode is `CMPA.L/W
D0,A0` (both registers at their own reset-state value of zero), Z is
now correctly asserted set and neither register is written.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for all twenty-four of this
Release's own new MATCH values before writing any code.
