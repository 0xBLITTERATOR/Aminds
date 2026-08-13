# Technical Specification — Accuracy Classification
Release: R0055_CPU_Move_PC_Relative_Indexed

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0054.

## Selected level: Functional Accuracy

Unchanged from R0003-R0054. R0055 reproduces `MOVE.L (d8,PC,Xn),Dn`'s
correct documented *effect*, including the real MC68000 fact that the
PC-relative base is the extension word's own address — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This is the project's NINTH addressing-mode mechanism, and the first
to combine two previously-separate complexities in one handler: an
extension word requiring bit-subfield decoding (index register type/
number, W/L size, 8-bit displacement — R0041's own Indexed machinery)
AND a program-counter base (R0053's own PC-relative machinery). It is
also the project's second structurally READ-ONLY mechanism, confirmed
and documented explicitly rather than assumed to transfer from R0053.

## Sec 20.2 — the base value, verified via Musashi's own C source for
this specific combination, not assumed from R0053 alone

`m68ki_get_ea_pcix` calls the same `m68ki_get_ea_ix` function R0041's
own handler is grounded in, passing `REG_PC` by value — captured
before the extension word's own read advances it, exactly matching
R0053's own `m68ki_get_ea_pcdi` finding. This equivalence was verified
fresh from a second, independent Musashi function rather than assumed
to transfer merely because both mechanisms are "PC-relative."

## Sec 20.2 — the index decode, confirmed identical to R0041's own by
direct inspection

`m68ki_get_ea_ix`'s own body decodes the brief extension word's
sub-fields identically regardless of what base it is given — the base
is a plain function parameter that never influences the extension
word's own bit layout. R0041's own decode logic is reused verbatim.

## Sec 20.2 — the project's second structurally read-only addressing
mechanism

Confirmed via Musashi's own opcode table (checked for the ABSENCE of
any `move ... pcix d`-shaped destination row, and for the absence of
the destination legend letter `x`) that PC-relative Indexed addressing
cannot be a destination `<ea>` on real MC68000 hardware, for the
identical Motorola-PRM reason as R0053's own `pcdi` finding — confirmed
fresh, not assumed to transfer.

## Sec 20.2 — the project's first nine-sibling non-collision proof

Checked against EIGHT prior sibling rows: the five `.L`-read
mode-010-through-110 rows, plus Absolute Short's (R0045), Absolute
Long's (R0049), AND PC-relative Displacement's (R0053) own now-real
mode-111 rows.

## Sec 20.2 — A7 aliasing: a mixed case, confirmed fresh per role

NOT APPLICABLE to the base (there is no base register at all, same
reason as R0053). APPLICABLE and CONFIRMED for the index role, reused
unchanged from R0041 — verified fresh rather than assumed to transfer
merely because R0041's own finding was established for an An-base
mechanism, not a pc-base one.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 50th consecutive Release). Memory access
continues through `am_memory_read16`/`read32`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

Immediate addressing (mode 111/100, the tenth and final MOVE
addressing-mode mechanism); JMP, JSR; every non-MOVE instruction
family's own addressing-mode support; odd-address checking;
cycle-accurate timing.
