# R0261 — Release-Specific Documentation

R0261 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-four more rows, distinguished from MOVE's own
existing rows purely by an already-excluded destination-mode field.

## Why MOVEA needed a different kind of Gate 0 rigor than TST

TST (R0260) was safe because it was self-contained - a brand-new
opcode line touching nothing else. MOVEA is real, common, and equally
high-value, but it is NOT self-contained: it shares MOVE's own
top-level opcode format entirely. The header's own doc comments had
already anticipated and excluded this exact encoding at nearly every
one of MOVE's own definition sites across R0009-R0058 - but "already
documented as excluded" and "independently re-verified as excluded" are
different levels of confidence, and this Release performed the latter:
every one of MOVE's own ~70 existing constants was directly reviewed
bit-by-bit before any new code was written, confirming destination-
mode-`001` truly is untouched, not merely asserted to be.

## Why 21 pre-existing tests needed updating, and how the other 9 similarly-named tests were correctly left alone

`test_cpu_move.c` carries 30 tests whose own names all contain
"does_not_misdecode_movea" - a naming pattern that, read superficially,
might suggest all 30 needed the same treatment. They did not. Each of
the 30 was individually read before any test file was touched, and
split into two genuinely different groups by the CONSTANT each one
actually uses: 21 use `OPCODE_MOVEA_{L,W}_D0_A0` (the literal MOVEA
encoding this Release now implements - these needed updating), while 9
use `OPCODE_MOVE_B_RESERVED_D0_A0` (MOVEA.B, which does not exist on
real hardware and remains correctly unimplemented) or
`OPCODE_MOVE_L_AN_DIRECT_SHAPE` (ordinary MOVE's own still-
unimplemented source-An form, a genuinely separate gap this Release
does not close). Treating all 30 identically - either updating none of
them (leaving 42 checks failing) or updating all 30 (silently
asserting MOVEA.B exists, a real correctness bug) - would each have
been a mistake; the per-test reading is what avoided both.

## Why the `pc`-advancement check, not a value check, was used to update the 21 legacy tests

Every one of the 21 updated tests calls `am_cpu_init` immediately
before taking its own `before` snapshot, meaning the source register
(`D0`) is always at its own zero-initialized value when the MOVEA
instruction executes. A value-based check (`cpu.a[0] == 0`) would be
uninformative here, since `a[0]` is ALSO zero-initialized - it would
pass whether the instruction genuinely executed (moving zero) or was
silently rejected (leaving the pre-existing zero in place), failing to
distinguish the two. `pc` advancement (`cpu.pc == before.pc + 2u`) is
the correct, positively distinguishing check instead, since a rejected
instruction leaves `pc` completely unchanged by this codebase's own
established fallible-operation convention.

## Why this Release's own arithmetic slip (caught, not shipped) is recorded here plainly

`test_movea_l_al_basic`'s own first-draft expected `pc` value (`0x188`)
was wrong by 2 bytes - a hand-arithmetic error in deriving `0x180 + 8`
instead of the correct `0x180 + 6` (the AL form's own real extension-
word cost, already correctly implemented in the handler and
independently cross-checked against MOVE's own already-frozen
`handle_move_l_al_dn`, which uses the identical `pc += 6u`). This is
recorded here, not silently corrected and forgotten, per the project's
own standing practice of documenting what actually happened during
validation.

See `specs/movea_semantics.md` for the full instruction-semantics
treatment.
