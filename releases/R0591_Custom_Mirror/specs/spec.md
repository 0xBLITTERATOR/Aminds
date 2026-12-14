# R0591 - Gate 1 specification (DRAFT, written at Gate 0/1 of the opening session; Gate 3 executes it after his ratification)

2026-12-14. Sonnet 5.5. Status: PROPOSED with ADR-0016 Amendment A3 (docs/gate1/adr_a3_draft.txt). Nothing under src/ or reference/ is changed by Gate 0 or Gate 1.
Authority: Manifest v2.2 -> Release Document -> the ratified A3 text -> this specification -> tests -> implementation (Manifest section 11.1).

## 1. The rule (the exact statement)

For a CPU bus cycle at 24-bit address `a` (resolution is per 16-bit cycle and per byte, ADR-0016 U1, unchanged):
if `(a AND $FF0000) == $DF0000` then the cycle is a custom-register cycle whose register offset is `(a AND $1FE)`, class ARBITRATED, in both directions, with the word-level
clause (1) for an even word address and the byte-level lane rule (2) for a byte (R0407, ADR-0023 D2) unchanged. At $DFF000-$DFF1FF the rule is the identity.
An offset no register claims, a register read at a write-only offset, a write at a read-only offset: the window's placeholder as today ($0000, ignored).

Not in the rule: DMA (every chipset pointer is already masked, ADR-0016 A1.2 item 3), the Copper's writes (they carry a register number, not an address), the untimed storage
helpers (they refuse a device window, today and after), the bench posture with no chipset attached (custom_reg_for_cycle returns 0 first: the window keeps the placeholder),
$DE0000-$DEFFFF, $C80000-$D7FFFF, $D80000-$DDFFFF (H-M2 stays).

## 2. Where (Gate 0 measured the form; the line numbers are main e884ae3e)

File `src/machine/am_memory.c` and the same two edits in `reference/src/machine/am_memory.c` (by base plus patch, ADR-0023 A1):
1. `k_window_table[]` (:145): the row `{ 0xDFF000u, 0xDFFFFFu, DEVICE, ARBITRATED }` becomes `{ 0xDF0000u, 0xDFFFFFu, DEVICE, ARBITRATED }`. ONE row, no added row, so a
   hit on the CIA windows, chip RAM or ROM executes the same compares as today and a custom-register hit the same one.
2. `custom_reg_for_cycle` (:438): the gate `(masked & 0x00FFFE00u) != 0x00DFF000u` becomes `(masked & 0x00FF0000u) != 0x00DF0000u`.
3. Comments only: the two lines name R0591, ADR-0016 A3, CC-52.
The trial that the research ran (AM_CUSTMIRROR) added a SECOND row ($DF0000-$DFEFFF) before the $DFF000 row and used the same widened gate; the form above is the same
behaviour with one compare less on the register page's path. Gate 0 built both machine and Reference in this form (scratch, never in the tree) and ran Blade Warrior and the
goldens: docs/gate0_research.txt sections 6 and 7.
Variant for Q2 (b), "only $DF0000-$DFEFFF" (the $DFF200-$DFFFFF page stays a placeholder): the gate needs a second compare to exclude $DFF200-$DFFFFF (and the row is split in two), i.e. extra
instructions on the register page's path in the hot read16/write16; not recommended (more code on the hot path for a hole no source asks for).
Variant for Q2 (c) (also $DE and $C80000-$D7FFFF): the gate becomes a range test on A23-A17 of the three banks and the table gains rows; each row is a map change (section 6.3).

## 3. Timing

The class is the register page's (ARBITRATED, H-M7): a mirror cycle contends for the bus exactly as $DFF00C does. The table row's class is what resolve_timed_cycle reads
before the decode, so the row must be ARBITRATED (the trial did the same). No new state, field, enum or function; no header change.

## 4. Tests (Gate 3 writes them in this release's own tests/host/; each FAILS on the base, every mutant killed)

T-M1 read: JOY1DAT/JOY0DAT/VPOSR/DMACONR seeded in the chipset, read by word at $DF000C, $DF0004, $DF0002 equals the read at $DFF000 + offset, machine AND Reference.
T-M2 write: a word write of POTGO ($0034 -> $DF0034) reaches the chipset as at $DFF034; a SET/CLR register (INTENA, $09A at $DF009A) keeps the word-level protocol (bit 15 decides).
T-M3 mirrors across the bank: $DF0200 equals $DF0000's register (A8-A1), $DF1000 equals $DFF000's, $DFEFFE equals $DFF1FE's, $DFF200 equals $DFF000 (Q2 a) / stays a placeholder (Q2 b).
T-M4 bytes: the lane rule at the mirror: `move.b $DF000D` reads JOY1DAT's low byte, `move.b $DF000C` the high byte; a byte write at $DF0035 follows the same rule as $DFF035.
T-M5 the edges: $DEFFFF and $DE0000 (Q2 a, b) and $D80000-$DDFFFF are still the unmapped placeholder; $E00000 is still unmapped.
T-M6 timing: a mirror read costs the same CPU clocks as the read at $DFF000+offset at the same beam position, machine AND Reference (the class ARBITRATED).
T-M7 the bench posture: with no chipset attached $DF000C is the window's placeholder as $DFF00C is.
T-M8 strobe and read-effect classes: a read of CLXDAT ($00E) through $DF000E clears the collision bits once and the beam merge happens (R0555), a strobe ($088) at $DF0088 fires once.
T-M9 the untimed storage helpers refuse the bank like the register page (no dishonest instrument).
T-M10 CPU/Reference identity: the same cycle script run through the machine and the Reference gives equal rows (the Oracle's own pairing).
Older assertions that pinned "$DF0000-$DFEFFF unmapped" (tests/machine/test_memory_map.c and any other; Gate 3 greps `0xDF0000`, `0xDF0`, `DFEFFF`) are amended where they live, annotated "R0591".
Mutants (each must be killed): the gate not widened; the row not widened; the mask $1FE replaced by $FFE (aliasing to the wrong register); the class UNCONDITIONED; the gate widened to $DE; the
bank accepted only for reads; the write direction dropped; the lane rule bypassed at the mirror.

## 5. The Oracle, the goldens, the regression (Gate 3 runs; Gate 0's measured values are in docs/gate0_research.txt)

- Oracle at epsilon = 0 (frames and audio): the acceptance set, Spooky Town, Blade Warrior (campaign script: 21,000 fields, 16,246 of them past the first mirror read), R0565's nine titles and
  the regression list of Gate 0; the F lines of machine, Reference and unmodified machine compared per title.
- Goldens: expected UNCHANGED (specs/goldens_plan.md); a differing line is a STOP, not a regeneration.
- Host cost (Gate 0 predicted none: no added compare, SC1 SAME; measured at Gate 3 as R0584's record 11b did: the bench A/B of the bus hot path, threshold +3 %).
- Reference guard: check_reference_frozen.sh verify with "plus 13 correction(s)", the twin check (the machine's two lines equal the Reference's two lines), the counts in the older guards ("twelve" -> "thirteen").

## 6. The board

See Release Document "The sitting" and docs/gate0/sitting_plan.txt. check_cck_structure.sh --verify on the final form reads SC1 SAME, SC2 DIFFERS at am_memory_read16 and
am_memory_write16 (1 instruction each, docs/gate0/evidence/cck_verify_r0591_form.txt), so his D-A3.8 rule requires the Spooky Town rule-L row.

## 7. Register rows proposed (text in docs/gate1/adr_a3_draft.txt A3.8; placed in STATE_OF_THE_ART_MILESTONE_STATE.md's games block at the freeze)

R-CUST-MIRROR-HW: no hardware evidence for any alias of the register page; the decode is a convention from two emulators and one title. Trigger: an A500 read of $DF000C or Gary's decode admitted.
R-CUST-MIRROR-RANGE: $DE0000-$DEFFFF and $C80000-$D7FFFF repeat the registers in both emulators and are NOT modelled (no title found needs them); $D80000-$DDFFFF the emulators disagree. Trigger: a title that uses them.
R-CUST-MIRROR-POTGO: the write half of the rule (POTGO at $DF0034, code at $EBAA) was never executed in the research's 21,000 fields (0 write hits in Gate 0's counting build): the write direction is carried by the
  emulators and by T-M2, not by a title's run. Trigger: a title or a script path that executes it.

## 8. Gate 2 amendments (2026-12-14, Sonnet 5.5; docs/gate2/review.txt, docs/gate2/applied.txt) - nothing he ratified changes

8.1 (C1) Section 1 and the A3 draft's sentence "the page $DFF000-$DFF1FF is the bank's last page and is the identity of the fold" is false ($DFFE00 is the last 512-byte page). The rule is unchanged: every
    512-byte page decodes alike (offset = a AND $1FF-with-bit-0-lane, i.e. a AND $1FE for the word); the page at $DFF000 is the one the map decoded before, where (address - $DFF000) equals the offset.
8.2 (C2) Section 2 gains a step 4: the OFF preprocessed identity (releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh, CS7) holds src/machine/am_memory.c's OFF preprocessing to the base plus
    every declared hunk; the rule is always on, so this release adds its declared hunk, cut by releases/R0591_Custom_Mirror/tests/host/recut_declared_r0591.sh (R0585's method) and applied last in that script.
    Also: tests/check_smp_barrier.sh pins the sha256 of src/machine/am_memory.c and reference/src/machine/am_memory.c; both pins move at this release, each previous value recorded on its line.
8.3 (C3) Section 2 step 3 (comments): the machine's "THE WINDOW" paragraph of custom_reg_for_cycle's header and R0586's comment at the am_memory_prefetch_read16 fast path are ANNOTATED in place, the table row
    and the gate carry a bracketed R0591 comment (the same text in both trees); the Reference's own "THE WINDOW" paragraph is frozen text and is not touched (the patch is two hunks, the two code lines).
8.4 (C4) tests/machine/test_memory_map.c's "$DF0000 UNMAPPED" row (the bench posture) still passes (a DEVICE placeholder reads $0000 with no chipset): its comment and label are annotated "R0591".
8.5 (C5) T-M5 gains the bank's ends inside ($DF000C, $DFFE0C, a byte at $DFFC0D) and, outside, $DEFFFE, $DEF00C, $DE000C, $DDF00C, $DC000C, $D8000C, $C8000C, $D7F00C, $E0000C, $E7FFFE, $E8000C, $E9000C, $BFF00C,
    $BF000C, the writes at $DEF034/$E00034/$DDF034/$C80034 not reaching the chipset, and a long read at $DF000A (two cycles). T-M7 has TWO postures, not three: a memory with a chipset and no clock is the mixed wiring
    state that has no hardware analogue and that the suites' machine_wiring_is_sound predicate excludes (am_memory.c, R0409); the bench posture (no chipset) is asserted, and the beam registers' behaviour with the
    clock is in T-M1 (VHPOSR, VPOSR). The direction rule at the mirror (a write to a read-only offset ignored, a read of a write-only offset $0000) is in T-M2. T-M6 is measured with bitplane DMA on, over 240 beam
    positions, and carries its own non-vacuity check (the register page differs from an UNCONDITIONED window).
8.6 (C6) The eleven check_reference_correction_*.sh that assert "plus 12 correction(s)" assert "plus 13" (annotated "R0591: was twelve"); R0540's record is not amended.
8.7 (C7) The sitting's reader (tests/target/read_h_blade_r0591.py): row 2 PASSES only if (a) the board Oracle PASSes over the run; (b) the [BI] lines are exactly ONE press of player 1's joystick (value 0x01-0x0F: up,
    down, left or right; no fire bit 0x10) and its release (0), nothing else (no key, no mouse, no second press, no player-2 value, no fire); (c) the press is at field >= 5,500; (d) >= 600 [BH] fields follow
    the press; (e) the press was FELT: the unmodified-machine replay of the same capture differs from the board's F lines within 3 fields of the press and not before it. Any other capture is REFUSED and the row repeated.
