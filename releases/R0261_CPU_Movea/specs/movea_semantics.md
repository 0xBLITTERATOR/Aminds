# Technical Specification — MOVEA Semantics
Release: R0261_CPU_Movea

## Objective
Derive the encoding and CCR effects of `MOVEA.W/.L <ea>,An` precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience"), with genuine care
given this Release's own structural coupling to the already-frozen
MOVE opcode surface.

## Why MOVEA is structurally coupled, unlike TST (R0260)

TST opened a brand-new opcode line (`0x4Axx`) with zero relationship
to any existing decode row. MOVEA shares MOVE's own top-level format
entirely — `00 SS DDD ddd sss rrr` — and is distinguished from
ordinary MOVE purely by its own destination-mode field (bits 8-6) =
`001` (An direct). This means implementing MOVEA correctly REQUIRES
verifying, not merely assuming, that none of MOVE's own ~70 existing
constants (R0009, R0025-R0058) already claims this encoding space.

## Overlap check: already anticipated, independently re-verified

Every one of MOVE's own existing constants was checked directly
before writing any new code. Every one uses `MASK = 0xF1F8` or
`0xF1FF`/`0xFFF8` with destination-mode bits 8-6 fixed to a value
OTHER than `001` (`000` = Dn, `010` = (An), `011` = (An)+, `100` =
-(An), `101` = d16(An), `110` = d8(An,Xn), `111` = the absolute/PC-
relative/immediate-as-destination-illegal case, which MOVE's own
encoding never uses as a destination at all since none of those
sub-modes are legally MOVE destinations). The header's own doc
comments at nearly every MOVE definition site (lines 202-232, 283,
332, 411, 486, 642, 772, 913, 1044) already explicitly call out "the
MOVEA-style adjacency hazard... already excluded" — this Release
re-confirms that claim by direct bit-level review rather than merely
trusting it, and finds it correct: destination-mode-`001` space is
provably untouched by any existing MOVE row.

## Encoding

Size field (bits 13-12): `11` = word, `10` = long — MOVE's own
established, if unusual, ordering (confirmed against the already-
frozen `AM_CPU_OPCODE_MOVE_L_DN_DN_MATCH = 0x2000` /
`MOVE_W_DN_DN_MATCH = 0x3000`). No byte form exists on real hardware
- an address register cannot hold a byte-sized quantity, already
noted at MOVE's own R0009 doc comment.

```
base = (size << 12) | 0x0040 | (srcmode << 3) [| srcreg for srcmode == 0b111]
size = 0x3000 (word) or 0x2000 (long)
```

`MASK = 0xF1F8` for the seven register-based source forms (Dn, An,
(An), (An)+, -(An), d16(An), d8(An,Xn) - only the destination
register, bits 11-9, and source register, bits 2-0, are wildcarded);
`MASK = 0xF1FF` for the five extension-word source forms (abs.W,
abs.L, d16(PC), d8(PC,Xn), #imm - only the destination register is
wildcarded, the source's own register field is fixed since it
distinguishes the five sub-forms from each other).

## CCR: no flags at all — confirmed via Musashi, not assumed from MOVE's own shape

MOVEA sets NO CCR flags whatsoever. Confirmed directly by reading
Musashi's own `movea,16,.,d`/`movea,16,.,a`/`movea,32,.,d`/
`movea,32,.,a` handlers — each is a bare one-line assignment (`AX =
MAKE_INT_16(DY)` or `AX = DY` or the `a`-suffixed An-source
equivalents), with zero `FLAG_*` writes of any kind anywhere. This is
NOT the same as "flags happen to end up unchanged because the
computation never touches them" the way some other mnemonics'
formulas might coincidentally behave — it is a hard architectural
fact about MOVEA specifically, distinct from ordinary MOVE (which
DOES set N/Z and clear V/C on every move). Proven with a dedicated
test using a ZERO operand — a value that WOULD set Z under ordinary
MOVE's own rule — confirming Z (and every other CCR bit) is left
completely untouched, positively distinguishing "no flags at all"
from "flags happen to come out matching by coincidence."

## Word-form sign-extension: the full register is replaced, not merely the low word

MOVEA.W's own word form sign-extends into the FULL 32-bit destination
register - confirmed via Musashi's own `AX = MAKE_INT_16(DY)`. This is
genuinely different from ordinary MOVE.W into Dn, which never
sign-extends and always preserves the destination's own upper 16 bits
(the two-sided partial-width idiom established at MOVE.B/W, R0009).
Address registers have no "upper bits preserved" concept on real
hardware - every write to An replaces the whole register, whether via
MOVEA.W (sign-extended) or MOVEA.L (verbatim). Proven with a dedicated
test that poisons the destination An's own upper bits before the move
and confirms they are NOT preserved (unlike the equivalent Dn-
destination MOVE.W case, which this codebase already proved preserves
them).

## Genuinely new addressing territory: An as a source operand VALUE

Source An direct (mode `001`) has NEVER been implemented for ordinary
MOVE in this codebase - confirmed via `grep`: zero
`AM_CPU_OPCODE_MOVE_*_AN_*` constants exist anywhere. MOVE's own
destination cannot be An (that is exactly MOVEA's own reason to
exist), but MOVE's own SOURCE could legally be An on real hardware,
and this codebase simply never built that source form for MOVE. MOVEA
is therefore the FIRST instruction in this codebase's own history to
read An as a source register via `read_address_register` (correctly
resolving the A7/USP-SSP alias) for the operand's own value being
moved, not a base address being added to. Proven with a dedicated
test confirming both the correct value transfer AND that the source
An register itself is left unchanged (An is read, never mutated, as a
MOVEA source).

## A7 aliasing: both source and destination roles, both privilege modes

MOVEA is the first mnemonic to exercise A7's own USP/SSP alias in BOTH
directions simultaneously across a single Release (source-An reading
and destination-An writing). Proven with dedicated tests: A7 as SOURCE
in supervisor mode correctly reads `ssp`, not `usp`; A7 as DESTINATION
in user mode correctly writes `usp`, leaving `ssp` untouched -
confirming `read_address_register`'s/`write_address_register`'s own
already-established alias resolution (R0022) generalizes correctly to
this genuinely new "An as operand value, not base address" usage.

## Twenty-one pre-existing regression tests required updating, not deleting

`test_cpu_move.c` carries 21 tests (dating back to MOVE's own original
releases) that construct a literal MOVEA-shaped opcode (`0x2040`/
`0x3040`, exactly matching this Release's own `MOVEA_{L,W}_DN` MATCH
values) and assert `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - correct at the
time they were written, since MOVEA genuinely did not exist. Now that
it does, these tests' own premise is false, and running the full
suite without updating them produces 42 failures (21 tests × 2 checks
each). Mirroring CLR's/NOT's own R0006/R0104 precedent for exactly
this situation, each was UPDATED (not deleted) to assert MOVEA's own
real effect: `AM_OK` returned, and `pc` advanced by exactly 2
(confirming the instruction was genuinely executed, not silently
rejected). A separate group of 9 similarly-named tests in the same
file were confirmed to require NO changes, since they test genuinely
different, still-unimplemented adjacent encodings: MOVEA.B (which
does not exist on real hardware at all, using a distinct
`OPCODE_MOVE_B_RESERVED_D0_A0` constant) and ordinary MOVE's own
source-An form (using a distinct `OPCODE_MOVE_L_AN_DIRECT_SHAPE`
constant) - both correctly re-confirmed still absent by this
Release's own scope.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for all twenty-four of this
Release's own new MATCH values before writing any code.
