# R0584 - Gate 1 specification: the three corrections A (motor), B (CIA mirrors), C (port 1 in the Reference), rule by rule, with their changes in both trees and their acceptance tests

2026-12-10. Sonnet 5.5 (the release's model, his Q7 a: Sonnet for every Gate). Status: PROPOSED for ratification with the amendment texts (`docs/gate1/ratification_questions.txt`); Gate 2 (blind; requested on Sonnet, see the Release Document's Model section and D-6) has run: PASS WITH CHANGES, applied (`docs/gate2/applied.txt`). Nothing here is in `src/` or `reference/`.

**Authority.** The ratified amendment texts govern this spec (Manifest 11.1): `docs/gate1/adr_amendments.txt` sections A (ADR-0061 A4), B (ADR-0016 A2), C (ADR-0034 A4). Where they disagree, the text wins and this file is fixed. Line numbers are those of the worktree `r0584-gate0-wt` at `4e75160a` (`main` 9d7aecb5 plus Gate 0), written **new** (`src/...`, `include/...`) and **Ref** (`reference/...`).

**Gate 3 works on a `main` that carries whatever has landed since** (the Reference patch is cut after R0580's, the ninth, tag `frozen-reference-r0580`; if another correction lands first the patch is cut after it and the letters/ids are reread).

| section | correction | text |
|---|---|---|
| A | the motor latch, OR of the previous and the new MTR* | `docs/gate1/adr_amendments.txt` A (ADR-0061 A4, C-DM11') |
| B | the CIA block repeats by A13/A12 | `adr_amendments.txt` B (ADR-0016 A2, CC-49) |
| C | the player-2 pointing model in the Reference | `adr_amendments.txt` C (ADR-0034 A4) |
| D | goldens | `specs/goldens_plan.md` |
| E | the Reference patch | `specs/reference_correction_plan.md` |
| F | the new machine's own obligations (CS7, pins, twins, sizes) | below |
| G | the Oracle and the games | below |
| H | performance | below |
| I | the verify integration | below |
| J | the board | below |
| K | the order of work | below |
| L | the register rows and the text of R-AUD-DATPEND | below |

**Out, named.** Rainbow Islands (D, a Copper MOVE to $1FA / $1C0-$1FC; his Q1 a, "fuori, ricerca breve": a separate research); Impossible Mission II (E, the audio `datpend`; his Q5 a, "resta aperto", row R-AUD-DATPEND). The scratch `AM_COPFIX` and `AM_AUDDATFIX` do NOT enter any file. The 68000 prefetch queue, the protection and disk titles, the 8520 datasheet as a source.

**Common to every section.**
- Each rule changes in both trees in the same release with the same text: the Reference by the patch (E), the new machine by ordinary edits.
- Every comment, header and register row that states the old rule is **annotated**, never silently rewritten. Each annotation names the release and the amendment.
- This release's NEW tests go in `releases/R0584_Games_Campaign_Corrections/tests/host/` (CLAUDE.md), and reuse existing harnesses by inclusion only where the file has no `main()`. An older test's assertion of a rule that a ratified amendment changed is amended **where it lives**, annotated "R0584 ADR-xxxx Ay". There is none for A and B (section F lists the checks that were read for this); the older Reference-guard scripts' patch COUNT is amended (section E).
- Every new test is written first and must **fail on the base** where the rule changes, or be declared a regression guard where it does not (R0563 C-8's split). Every rule has at least one **mutant** the new tests kill (`tests/host/mutate_camp.py`, R0565's `mutate_games.py` shape).
- Builds follow the session rules: `TMPDIR=/home/francesco/aminds-build/tmp nice -n 19`, build trees under `/home/francesco/aminds-build/`, at most two (Gate 0 ran three) heavy jobs at once, `df -h /` before a run and stop under 3 GB. The ROM and the ADFs are read in place, never copied or committed, and no ADF-derived bytes (pixels, hashes of pixels, dumps) go in committed files; input scripts (text) are this release's own and may be committed.
- **Every test is one source built twice** (R0565's shape), against `aminds_machine` and, with `R0584_TREE_REFERENCE`, against `aminds_reference`. Section C's test is built against the two PAD2 libraries instead (below). The shared harness is `tests/host/r0584_common.h` (a `CHECK` macro, `TREE_NAME`, `R0584_BASE` for the fail-first build never built by CMake). Every assertion a mutant must fail is printed `*** T-<id>`.

---

## A. The motor latch (ADR-0061 A4, C-DM11')

**State.** None. `prev_pins` already exists (`am_drive_t`, stored at `src/machine/am_drive.c:987-989`, read at :908); its bit 7 (AM_DRIVE_PIN_MOTOR) is inside the stored mask ($8F for DF0). No size pin moves.

**Rule, exactly** (new `src/machine/am_drive.c:940`, Ref `reference/src/machine/am_drive.c:792`, same text in both trees):

```c
if (!sel0_prev && sel0_now) {
    drive->motor = (uint8_t)((((pins & AM_DRIVE_PIN_MOTOR) == 0u) || ((prev & AM_DRIVE_PIN_MOTOR) == 0u)) ? 1u : 0u);
}
```

The condition on the `if` is unchanged (SEL0*'s falling edge alone). `prev` is the local `prev = drive->prev_pins` (:908), the pin level of the previous event; `pins` is the live level (CONV-DT1, unchanged for the current level). In an `AM_EXT_DRIVES` build the same statement serves every unit (`sel0_*` are the unit's own select); no `#ifdef` is added around it.

**Comments (both trees).** The comment above the latch (:926-941 new; Ref :778-791) gains a paragraph "R0584 (ADR-0061 A4, C-DM11')": the rule, "previous means the previous event's pin level", and that CONV-DT1's "PB7 is never read from prev_pins" is about the CURRENT level (A4.3 (b)). The C-DM11 sentence stays, annotated as amended.

**Tests** (`tests/host/test_camp_a_motor.c`; the drive harness of `tests/machine/test_disk_drive.c` is RESTATED in `r0584_common.h` (that file defines `main()`): a real machine through `am_machine_init`, CIA-B DDRB := $FF, PRB written through `am_memory_write8` at $BFD100, `elapse()` of 8 CCK between writes so each write is its own event; DF0 motor read from `m->drive.motor`. PRB bits: 0 STEP*, 1 DIREC, 2 SIDE, 3 SEL0*, 4-6 SEL1*-SEL3*, 7 MTR*). Each case starts from a fresh machine, power-up posture (prev $8F, motor 0), unless it says otherwise.

| id | case (PRB writes in order) | expected motor |
|---|---|---|
| T-A1 | $7F, $F3 (Crazy Cars II's pair: MTR* low, then MTR* high with SEL0* low) | **1**. **Fails on base** (the base latches the new level, 0). |
| T-A2 | $7F, $77 (the standard motor-on: low in both) | 1 (regression guard) |
| T-A3 | start with motor on via $7F, $77; then $FF, $F7 (high in both, the standard motor-off) | 0 (regression guard) |
| T-A4 | $FF, $F7 from power-up (high in both, motor was off) | 0 (regression guard) |
| T-A5 | $FF, $77 (high before, low after: the existing C-DM11 case) | 1 (regression guard; the existing assertion `test_disk_drive.c:297-303`) |
| T-A6 | motor on via $7F, $77 (now selected); then $F7 (MTR* rises, SEL0* unchanged: no falling edge) | stays 1: the latch is clocked by SEL0*'s falling edge alone (regression guard) |
| T-A7 | $7F, $FF, $F3 (MTR* low two events ago, high in the event just before): "previous" is ONE event back | **0**: previous MTR* high, new high. Distinguishes "previous event" from "any earlier low". Passes on base (a guard); kills A-M4. |
| T-A8 | from motor on ($7F, $77): $FF (SEL0* rises, MTR* high: no latch), then $F3 (SEL0* falls, MTR* high before and after) | **0**: the motor-off path through a deselect; the OR does not hold the motor on. Passes on base (a guard); kills a mutant that ORs the motor's own state (`drive->motor`) into the condition. |
| T-A9 | the ORIGINAL base pair from a different earlier posture: $7F, $7F, $F3 (a no-edge repeat, then the edge) | **1** (prev is the repeated $7F's level) |
| T-A10 | in a build with AM_EXT_DRIVES, DF1 attached (R0570's `am_bus_drive_attach_unit`, select bit $10): $7F, $EF (MTR* low, then MTR* high with SEL1* low) | DF1's motor **1**, DF0's motor still 0 (SEL0* never fell). Built as a third copy of the test source against `aminds_machine_xd` (the library exists, `CMakeLists.txt:145-157`); fails on base; not built against the Reference (the Reference has no AM_EXT_DRIVES). The default (non-XD) cases T-A1-T-A9 and the XD case share the ONE statement, so a mutant of the XD-only `#ifdef` branch (`sel0_now` taken from `drive->sel_pin`) is NOT killed by T-A1-T-A9: T-A10 covers it, and only it. |
| T-A11 | (Gate 2 finding 4) an intervening DDRB event: $7F, then a DDRB write that leaves the driven pins unchanged (CIA-B DDRB := $FF again, which is an `am_drive_pins_event` that re-stores the same pins), then $F3 | **1**: "previous" is the level the last event left, and that event changed nothing, so MTR* is still low. Fails on base (the base latches the new level, 0); both pinned emulators agree (their prev_data is the last PRB write, $7F). Pins A4.3 (a') for the unchanged-level case. The DDRB write that CHANGES the level of PB7 is deliberately not a test: the model and the emulators differ there (A4.3 (a'), R-DM-MTR-PREV), and the text does not claim the emulators' reading. |

Expected values are written from A4.2-A4.3's text, never read back from the implementation. T-A1, T-A9, T-A10 and T-A11 are the new behaviour (they FAIL on base); T-A2-T-A8 are regression guards (they pass on base and on the new tree; T-A7 and T-A8 exist to kill mutants).

**Mutants** (in `mutate_camp.py`, applied to BOTH trees):
- A-M1: revert to the new-level-only rule (T-A1 fails);
- A-M2: the old-level-only rule, `(prev & MOTOR) == 0` alone (T-A5 fails);
- A-M3: AND instead of OR (T-A1 and T-A5 fail);
- A-M5: the condition also ORs `drive->motor != 0u` (the motor's own state): T-A8 fails;
- A-M6: `prev` taken from the last PRB write only (a shadow byte updated in the PRB branch alone): equivalent to the machine on T-A1-T-A10 and killed by nothing; recorded as an EQUIVALENT mutant on the tests, the difference being exactly the DDRB-level case that A4.3 (a') names and does not test;
- A-M4: the previous level read from two events back (a second stored byte stands in; T-A7 fails). Built as a scratch edit that keeps a shadow of `prev`.

**Existing tests and guards read for A** (no assertion amended; annotations only): `tests/machine/test_disk_drive.c:281-303` (the C-DM11 case: still true, annotated "R0584 ADR-0061 A4"); `tests/check_drive_event_closure.sh` (its header's "PB7 is never read from prev_pins": annotated; none of its seven clauses counts reads of PB7, checked by reading the clauses); the host tests that write PB7 and SEL0* together (grep at Gate 3: `AM_DRIVE_PIN_MOTOR`, `0x7F`, `0xF3`/`0xF7` in `tests/machine/` and `releases/*/tests/host/`; each hit is listed in the Gate 3 record with its effect).

**Reference twin.** Same statement, same two-line comment paragraph; checked by `check_r0584_twins.sh` (section F item 6).

---

## B. The CIA block repeats (ADR-0016 A2, CC-49)

**State.** None. The window table (`k_window_table`, new :125-142, Ref the same) is UNCHANGED.

**Rule, exactly** (`src/machine/am_memory.c`, both trees; the fold function is the same text in both).

1. One new function, defined before `resolve_cycle` (new ~:154), `static` and small enough to inline:

```c
/* R0584 (ADR-0016 A2, CC-49): with A23-A21 = 101 the CIA windows repeat, selected by A13/A12 (node014B).
 * (1,0) -> CIA-A's window, (0,1) -> CIA-B's; A13 = A12 is not folded. Every other bit is a don't-care. */
static uint32_t cia_fold(uint32_t masked)          /* masked = address & 0x00FFFFFFu */
{
    if ((masked & 0x00E00000u) == 0x00A00000u) {
        uint32_t sel = masked & 0x00003000u;        /* A13, A12 */
        if (sel == 0x00002000u) { return 0x00BFE000u | (masked & 0x00000FFFu); }
        if (sel == 0x00001000u) { return 0x00BFD000u | (masked & 0x00000FFFu); }
    }
    return masked;
}
```

2. **Site 1, `cia_for_cycle`** (new :274, Ref :266). Directly after the `chipset == NULL` early return, before the two window compares:

```c
if ((masked & 0x00E00000u) != 0x00A00000u) { return -1; }   /* new machine; `return NULL;` in the Reference's pointer form */
masked = cia_fold(masked);
```

   The rest of the function is unchanged (the two window compares, the lane parity, `*out_reg = (masked >> 8) & 0xF`). Every CIA address has A23-A21 = 101 ($BFD000 and $BFE000 are $BF....), so the early-out cannot change a CIA decision; it REPLACES, for every other access (chip RAM, ROM, custom, slow RAM), the two range compares that follow today: one AND and compare for two. (If the compiler already folds the compares, the early-out is neutral; Gate 3 measures it.)

3. **Site 2, `resolve_cycle`** (new :166, Ref :166). The table loop is unchanged and runs first. ONLY on the fall-through (the code after the loop, where `r.kind = AM_MEMORY_REGION_UNMAPPED` is set today) the fold runs, once:

```c
/* fall-through: no row claimed `masked`. R0584 (ADR-0016 A2): fold the CIA block, then look the folded address up in the same table. */
folded = cia_fold(masked);
if (folded != masked) { masked = folded; /* look it up again: the loop above, once more */ }
```

   **The primary form (Gate 2 finding 3):** the table loop is moved, unchanged, into a `static` helper `resolve_table(masked, &r)` that both the first pass and the fold call; the fall-through calls it once more with the folded address. **The pass loop (`for (pass = 0; pass < 2; pass++)`) around the table loop is FORBIDDEN**, unless the Gate 3 disassembly of `am_memory_read16`/`write16` shows the hit path identical to the base's: a pass counter adds an initialisation (and may change inlining and register allocation) on every access, and the hit path is the one SC2 and R0565's +2.4 % / +5.0 % measurement are about. The constraint, whatever the form: **no instruction is added on any access that hits a table row** (chip RAM, ROM, custom block, the two CIA windows): a table hit leaves the function exactly as it leaves it today; the one exception is `cia_for_cycle`, where a CIA-window hit runs the early-out and the fold step (ratification check W6). The folded address lands inside $BFD000-$BFDFFF or $BFE000-$BFEFFF, so the second pass returns DEVICE, class ESYNC, offset = folded - base, the same values as the window itself.

   **Gate 3 departure from the primary form (record section 11b; the rule, the +3 % threshold and the hit-path constraint are unchanged).** The helper form built, but its disassembly showed the cost Gate 2 feared in another place: `resolve_cycle` stopped being inlined (a real function, 0x1dc bytes, called from every accessor), and the host bench read +3.43 / +4.94 / +4.94 % (wb13 / spooky / sota). The form kept is the one the instruction above names as the constraint: **`resolve_cycle`'s table loop is the base's own text, unchanged and inline; the fall-through (the `r.kind = AM_MEMORY_REGION_UNMAPPED` block) is replaced by `return resolve_fold(masked);`, where `resolve_fold` is `static __attribute__((noinline, cold))`, folds with `cia_fold`, looks the folded address up in the same table and otherwise returns the same UNMAPPED triple.** There is no `resolve_table`. The folded address lands only in the two DEVICE rows, so the CHIP row's offset mask is not needed in `resolve_fold`. Behaviour is identical to the primary form (T-B1..T-B9 and the mutants unchanged).

   The reset overlay in `resolve_timed_cycle` (:207) is tested before `resolve_cycle` and covers $000000-$03FFFF: untouched.

4. **The untimed storage helpers** (`am_memory_storage_*`, which call `resolve_cycle` directly, :1337-1459) resolve through the same function and therefore through the fold: they answer for an alias exactly as for the window (a device window is refused: the same status).

5. **Not changed.** `custom_reg_for_cycle` (the $DFF window: A23-A21 = 110, never 101); the lane rule in `cia_for_cycle` (ODD byte in CIA-A's window, EVEN in CIA-B's, ADR-0022 D3); `timed_byte_read`/`timed_byte_write`; `bus_cycle`'s address argument (`address & 0x00FFFFFF`: the class comes from `resolve_timed_cycle(...).cls`, which is the folded window's ESYNC); `am_cia`, `am_chipset`; every other file. The fold is applied to the 24-bit masked address only (F-M5).

6. **Comments and header** (both trees): the comment above `cia_for_cycle` (new :255-273) gains a paragraph "R0584 (ADR-0016 A2): the windows repeat across $A00000-$BFFFFF by A13/A12; the corners A13 = A12 are not folded (CC-49, R-CIA-CORNER-00/-11)" and the A0 paragraph's "paired label transposition" is annotated with the node's pattern dissent (A2.3); the rows :139-140 gain an annotation; `include/aminds/am_memory.h`'s map description (:375-376 area) gains the repeat. Frozen text is annotated, not rewritten.

**Verification of the hit path (Gate 3, required, not only the +3 % bench).** Gate 3 compares the hit path of the candidate against the base: `objdump -d` of the inlined bodies of `am_memory_read16` and `am_memory_write16` (and `resolve_timed_cycle`, the byte accessors) in the base and the candidate F images, or the SC2 instruction count of `check_cck_structure.sh` with its reading; the instructions on the table-hit path are listed side by side and must be identical, the added code appearing only on the fall-through and in `cia_for_cycle`'s early-out. The comparison is in the Gate 3 record. A host bench inside its noise spread proves nothing about the hit path (R0565 measured the noise at the order of the effect).

**Form 2 (the fallback), named so Gate 3 can decide on measurement and not on taste.** Gate 0's scratch folded in `resolve_cycle` and `resolve_timed_cycle`, ahead of the loop, with an `getenv` gate. R0565's Gate 3 measured the same shape for chip RAM (a range test before the loop) at +2.4 % (Workbench 1.3) and +5.0 % (Spooky Town) against base, and the table form at about 0 (`releases/R0565_Games_Corrections/docs/gate3_record.md`, section 9). The specified form (fall-through fold plus the early-out) adds nothing on a table hit; form 2 is kept only if form 1 does not build as described. The choice and the figures are recorded.

**Performance check (Gate 3, before any board image; section H).** `resolve_cycle` and `cia_for_cycle` are inlined into `am_memory_read16`/`write16`, `resolve_timed_cycle` and the byte accessors (SC2, Gate 0 t3 section 3).

**Tests** (`tests/host/test_camp_b_cia.c`; the memory-map harness of `tests/machine/test_memory_map.c` is restated in `r0584_common.h`; a real machine (`am_machine_init`, so a chipset is attached) for T-B1-T-B8, a bench memory without chipset for T-B9; a synthetic ROM image, never the real ROM). CIA registers used as storage: DDRA (r = 2) and DDRB (r = 3) read back what was written ($BFE201 / $BFE301 for CIA-A, $BFD200 / $BFD300 for CIA-B), so reading needs no timing and no side effect.

| id | case | expected |
|---|---|---|
| T-B1 | CIA-A through its alias, odd byte: write8 $5A at **$BDE301**, then at **$B3E301**, **$BEE301**, **$A02301** ((A13,A12) = (1,0), r = 3) | each time read8 $BFE301 = $5A before the next write, and read8 of the alias itself = $5A: CIA-A's DDRB through the alias, both ways. **Fails on base** (the alias is unclaimed: reads $00). |
| T-B2 | CIA-B through its alias, even byte: write8 $3C at **$B9D200**, then at **$B1D200**, **$BED200**, **$A01200** ((A13,A12) = (0,1), r = 2) | each time read8 $BFD200 = $3C and read8 of the alias = $3C: CIA-B's DDRA. **Fails on base.** |
| T-B3 | the node's own address: the canonical windows still work and the alias is the SAME register: write8 $11 at $BFE301, read8 $BDE301 = $11; write8 $22 at $BFD200, read8 $B9D200 = $22 | both reads right. **Fails on base** (the alias reads). |
| T-B4 | the corners (CC-49, R-CIA-CORNER-00/-11): write8 $77 at $B90301, $A00301, $BF0301 ((A13,A12) = (0,0), odd) and at $B90200, $A00200 ((0,0), even); and at $BFF301, $BDF301, $A03301 ((1,1), odd) and at $BFF200, $BDF200 ((1,1), even) | every write AM_OK; CIA-A DDRB still $00 and CIA-B DDRA still $00 at the end (read at the CANONICAL windows); read8 at each corner address = $00. **Regression guard** (the base behaves so). Kills B-M3. The test source carries, beside the expected `$00`, a comment naming R-CIA-CORNER-00 and R-CIA-CORNER-11: the `$00` is the machine's UNMAPPED value (CC-49), the two pinned emulators return other values there, and a later change of CC-49 is made in this test and in the rows together. |
| T-B5 | outside the block (A23-A21 != 101), same low bits as T-B1/T-B2 ((A13,A12) = (1,0)): write8 $77 at **$9FE301** (A23-A21 = 100, the DEVICE row), **$DFE301** (110, unmapped), **$E3E301** (111, unmapped), **$5DE301** (010, the DEVICE row) | no CIA register changes (CIA-A DDRB still $00); each read8 = $00. **Regression guard**. Kills B-M6. (`$00` is the UNMAPPED/placeholder value of the machine; same comment as T-B4.) |
| T-B6 | lanes (ADR-0022 D3 through the alias): byte write $A5 at the WRONG parity: **$BDE300** ((1,0), even, a CIA-A alias) and **$B9D201** ((0,1), odd, a CIA-B alias) | no chip selected: CIA-A DDRB and CIA-B DDRA unchanged; read8 at those addresses = $00. Word write16 $A55A at **$BDE300**: the odd byte ($BDE301) reaches CIA-A DDRB = $5A, the even byte ($BDE300) reaches nothing (CC-1, per byte); word write16 $A55A at **$B9D200**: the even byte reaches CIA-B DDRA = $A5, the odd byte ($B9D201) nothing. Long write32 $11223344 at **$BDE300**: its four bytes are four cycles ($BDE300 $11 and $BDE302 $33 at the even parity reach nothing; $BDE301 $22 and $BDE303 $44 reach CIA-A DDRB in order): DDRB = $44 at the end. **Fails on base** for the writes that reach a chip. |
| T-B7 | **differential**: 4,096 byte writes at addresses drawn by a fixed generator (xorshift32, seed $5A17B0C0) inside the block, A23-A21 forced to 101, (A13,A12) forced to (1,0) or (0,1) alternately, the other bits free (A20-A14, A11-A8, A7-A0), the value from the generator; each paired with its canonical address computed in the TEST by the node's formula ($BFE000 or $BFD000, OR (a AND $FFF)); two machines, M1 receives the writes at the alias, M2 at the canonical, both reset-fresh, in the same order | the registers selected are r = A11-A8 and include PRA/PRB/timers/ICR/CRA/CRB (side effects are fine: BOTH machines do the same writes): after the 4,096 writes `am_chipset_state_equal(&M1.chipset, &M2.chipset)` returns equal and the two `am_cia_t` pairs are `memcmp`-equal. **Fails on base.** The seed and the first 8 pairs are printed. (The timing: M1 and M2 step the same number of CCK between writes, so the E-clock phases agree.) |
| T-B8 | the class: one timed byte read at the alias $BDE301 and one at the canonical $BFE301, from two fresh machines at the SAME colour-clock phase, for the eight phases of the E clock | the cycle costs the same number of colour clocks at each phase (class ESYNC: the E clock, R0408; the instrument is the cycle accounting of `tests/machine/test_machine_timed_bus.c`, restated). **Fails on base** (the alias is UNCONDITIONED there). Kills B-M4. |
| T-B9 | the storage helpers and the bench posture: `am_memory_storage_write16/read16` at $BDE300 and at $BFE300 (identical status for the two); and a bare `am_memory_init` (NO chipset): read8/write8 at $BDE301 | alias and canonical give the same status (the device window's refusal, U6); with no chipset the read is $00 and the write AM_OK (the window's placeholder, as `tests/machine/test_memory_map.c:330-332`). **Fails on base** for the status of the alias. |
| T-B10 | the existing assertions of `tests/machine/test_memory_map.c` (:105-129, :330-342, :388-398, :609) | all PASS, UNAMENDED: they use the windows ($BFD000, $BFE001), the corners ($A00000: (0,0); $BF0000: (0,0); $BFF000: (1,1)) and the neighbours, all unchanged by design. |
| T-B11 | the node's PRINTED patterns, instantiated at r = 2 (DDRA of each chip: a pure-decode check, no drive pins, no drive latch side effect; Gate 2 NIT 7) with the x bits NOT all zero, so as not to reuse T-B1/T-B2's addresses (the all-zero instantiation, $A01200 and $A02201, would be T-B2's own): A20 = 1, A19-A16 = 0101, A15-A14 = 10, A7-A1 = 1010101. "CIAA 101x xxxx xx01 rrrr xxxx xxx0" = **$B592AA** (1011 0101 1001 0010 1010 1010); "CIAB 101x xxxx xx10 rrrr xxxx xxx1" = **$B5A2AB** (1011 0101 1010 0010 1010 1011) | $B592AA is (A13,A12) = (0,1), even: CIA-B's alias with the CIA-B parity (it reaches CIA-B's DDRA, read at $BFD200, not CIA-A's); $B5A2AB is (1,0), odd: CIA-A's (it reaches CIA-A's DDRA, read at $BFE201, not CIA-B's). Distinct values are written at the two addresses; both registers read back at the CANONICAL windows. The test records the dissent (A2.3) as an executable assertion with the source comment: the printed labels are exchanged; the machine follows the prose. |

**Notes on the table.** Every address was extracted bit by bit by an independent script at Gate 1 (A23-A21, A13, A12, A11-A8, A0 printed for each; `docs/gate1/citation_check.txt`, section 5). The test files carry literal rows (address, access, canonical address, expected value); none is computed by `cia_fold`. CIA-A DDRB (r = 3) and CIA-B DDRA (r = 2) are the storage registers: they read back what is written and the machine models no pin on them (Gate 3 confirms by reading the chip's code at those registers; if a side effect is found the rows switch to the timer latch registers TALO/TAHI, which read back after a LOAD strobe).

**Mutants (both trees):**
- B-M1: fold off (the function returns `masked`): T-B1, T-B2, T-B3, T-B7 fail;
- B-M2: lanes swapped (`sel == 0x2000` returns the CIA-B window and the reverse): T-B1, T-B2, T-B3, T-B7 fail;
- B-M3: the fold also applied to A13 = A12 = 0 (maps it to CIA-A): T-B4 fails;
- B-M4: the fold in `cia_for_cycle` only (not in `resolve_cycle`): T-B8 fails (the class stays UNCONDITIONED);
- B-M5: the fold in `resolve_cycle` only: T-B1, T-B2, T-B7 fail (no chip reached);
- B-M6: the guard widened to A23-A22 = 10 ($800000-$BFFFFF): T-B5 fails ($9FE201 aliases);
- B-M7: the mask `& 0x00000FFFu` replaced by `& 0x00000F01u` (A7-A1 forced zero): T-B7 passes (the A7-A1 are don't-cares for the CIAs, no observable difference): recorded as an EQUIVALENT mutant, with the reason (not a gap). Only A11-A8 and A0 are read by `cia_for_cycle`; `resolve_cycle`'s offset (folded - base) for the untimed storage helpers differs under B-M7 (the low bits of the offset), which is harmless: a device window is refused there, whatever the offset (Gate 2 finding 6);
- B-M8: the early-out in `cia_for_cycle` removed: all behavioural tests PASS (the early-out cannot change a CIA decision), so it is EQUIVALENT on the behaviour, but it is NOT left to the performance bench (a +3 % host bench with noise at the order of the effect cannot protect it). It is protected by the twin check (section F item 6), which asserts that the early-out line (`if ((masked & 0x00E00000u) != 0x00A00000u)`, with the declared `return -1;` / `return NULL;` form) is present exactly once in `cia_for_cycle` of EACH tree: the one-line mutant (removal in either tree) makes `check_r0584_twins.sh` fail. Killed there, not by the tests.

**Existing tests read for B** (no assertion amended): `tests/machine/test_memory_map.c:105-129, 330-342, 388-398, 609` (the addresses used are the windows themselves and the corners, all unchanged); Gate 3 greps `0xA[0-9A-F]{5}`, `0xB[0-9A-D][0-9A-F]{4}` and `0xBF` in `tests/` and `releases/*/tests/host/` and lists each hit with its A13/A12; a hit with A13 != A12 whose test depended on UNMAPPED is amended where it lives ("R0584 ADR-0016 A2").

---

## C. The player-2 pointing model in the Reference (ADR-0034 A4)

**State.** The Reference's `am_pointing_model_t` gains `sw2` and `p2` under `AM_CORES_USB_PAD2` (exactly as the machine's); with the macro undefined it is the struct of today.

**Rule, exactly.** The patch adds to the Reference's two files the guarded text of the machine's, UNCHANGED:
- `reference/include/aminds/am_pointing_model.h`: the two arg-description comment lines (the machine :51-53 and :55-59), the constants block (machine :62-71), the struct block (:135-139);
- `reference/src/machine/am_pointing_model.c`: the six `#ifdef AM_CORES_USB_PAD2` blocks of the machine's file (:149-193 with its `#else`, :231-235, :271-275, :336-341, :345-371, :409-426 with its `#else`).

**Not taken**: `am_pointing_model_hash` and its guarded line (machine :451-476), R0521's declaration (header :178-183), R0565's comment sentence in the header (:101-104). The Gate 0 scratch replaced the Reference's two files WHOLE with the machine's; the patch does NOT: the Reference is not hashed and the sentence is the machine's own field-length fact. (Gate 0 evidence for the equivalence: with the hash present the Oracle never calls it; its absence changes no output.)

**Macro off, nothing changes.** With `AM_CORES_USB_PAD2` undefined, `-E -P` of both Reference files equals `-E -P` of the base's (section F item 5), the `aminds_reference` library, `refexport` and the goldens are identical to R0580's.

**Bench builds, the dedicated targets** (the form of ADR-0034 A4.2; his Q5's option a, which this spec assumes):
- `aminds_reference_pad2`: the Reference's ten sources (`CMakeLists.txt:2203-2214` list), `PUBLIC AM_CORES_USB_PAD2`, the same options and definitions as `aminds_reference`;
- `refexport_core_pad2` (`tools/refexport/refexport.c` against it), `refexport_pad2` (`refexport_main.c`);
- `refexport_core_new_pad2` (`tools/refexport/refexport.c` and `src/hal/am_input_record.c`, `RX_NEW_MACHINE=1`) against the **existing** `aminds_tp_machine` (R0578's PAD2 machine library), `refexport_new_pad2`;
- `oracle` is not rebuilt: it reads rows and audio, includes nothing macro-dependent (checked at Gate 3 by `nm`/by building it twice: byte-identical objects).
No default library, test or exporter changes; R0578's TP-3.7 stands, with two named exceptions: R0578's own and these. The names are outside `aminds_machine_cores*` (CS10).

**Tests** (`tests/host/test_camp_c_pad2.c`, ONE source built against `aminds_tp_machine` and against `aminds_reference_pad2`, including only `am_machine.h`, `am_chipset.h`, `am_pointing_model.h`: no HAL). A real chipset (`am_machine_init`, R0471's technique), the model bound to ports 0 and 1; pins read back by `am_chipset_custom_read` (JOY0DAT/JOY1DAT), CIA-A PRA bits 6/7 and POTGOR, decoded by Table 8-3 as `releases/R0578_USB_Two_Players/tests/host/test_tp_model.c` does (its `model` group, whose cases this file RE-USES BY STATEMENT, not by inclusion: that file defines `main()`).

| id | case | expected |
|---|---|---|
| T-C1 | `DEV_STATUS 0x0B` (player 2 attached), `SW` $40 \| bits for each of the 4 directions and both buttons | player 2's joystick appears on the FIRST port: JOY0DAT's direction bits as Table 8-3 for each direction, CIA-A PRA bit 6 low for button 1, POTGOR bit for button 2. **Fails on the Reference BASE** (no `sw2`: compile-time absent; the fail-first build is a test with `R0584_BASE` that checks the Reference's un-patched behaviour by posting the events and reading no change). |
| T-C2 | the owner states: attach (`p2` 0 -> OWNED), the mouse's attach EDGE (OWNED -> RELEASE -> NONE with the all-open word once), player 2's detach `0x0A` | `p2` follows A3.5; the release field presented BEFORE the pointing device is stepped; the first port returns to the mouse |
| T-C3 | both players, both ports: player 1 on the second port and player 2 on the first, every combination | the two ports independent; closures OR as TP-5.6 |
| T-C4 | every ARG of both types (the 64 SW words with bit 6 set and clear; the DEV_STATUS values $00-$0F) | the model's response equals the table R0578's `test_tp_model` writes (a literal table in this file, from A3.1/A3.2, not read back) |
| T-C5 | **differential**: one fixed script of 400 events (a fixed generator), run against both libraries; after EACH event the model's `sw`, `sw2`, `p2`, the four joy-pin words read back, and the counters are printed to a trace file | the two traces are byte-identical (`cmp`): the Reference twin equals the machine's by output. `run_camp_c_diff.sh` runs the two executables and `cmp`s. |
| T-C6 | **macro off**: the file is also compiled against the DEFAULT `aminds_reference` (no macro), with the PAD2 cases `#ifdef`'d away | the model behaves as R0580's: posting `SW` $40\|x sets only the low six bits (bit 6 ignored), `DEV_STATUS 0x0B` is "attached, switch" (bit 3 ignored): regression guard that the default Reference ignores the bits as today |

**Tests that are scripts** (all in `tests/host/`, section F): `check_r0584_off_identity.sh` (the macro-off preprocessed identity, F item 5), `check_r0584_twins.sh` (the six blocks equal in both trees, F item 6), `exporter_identity_r0584.sh` (the default exporters' output with the patch equals the base's, byte for byte, on the three acceptance titles at their full length: R0578's `exporter_identity_r0578.sh` adapted, which it does not edit).

**Mutants (the Reference tree, by the patch's text):** C-M1: the release field's `#ifdef` branch removed (T-C2 fails); C-M2: `sw2` presented on the SECOND port (T-C1 fails); C-M3: the owner never released by the mouse's attach edge (T-C2 fails); C-M4: the guard macro misspelt (T-C1 and T-C5 fail; T-C6 passes: the macro-off posture); C-M5: a block's `#else` text altered (`check_r0584_off_identity.sh` fails).

**The Oracle on the title.** Live and Let Die (11,000 fields, the campaign's C2 script; "pad status 11" and "joy sw 0x40\|bits"): the machine (`refexport_new_pad2`) against the corrected Reference (`refexport_pad2`), Oracle frames and audio PASS at epsilon = 0 (Gate 0: PASS with the pair; unmodified pair FAILS at field 4620, `docs/gate0/t1_titles.txt` C).

---

## D. The goldens (see `specs/goldens_plan.md`)

Expected UNCHANGED: the corrected Reference with the macro off reproduces `golden/*/manifest.txt` field for field on the three acceptance titles (Gate 0 t3: 0 of 3 differ). The plan states the check, not a regeneration; a difference STOPS Gate 3 (it would need his word).

## E. The Reference patch (see `specs/reference_correction_plan.md`)

One patch, `reference/corrections/R0584_games_campaign_corrections.patch`, the tenth, five files (`src/machine/am_drive.c`, `am_memory.c`, `am_pointing_model.c`, and the headers `include/aminds/am_memory.h` (a comment annotation) and `am_pointing_model.h`), tag `frozen-reference-r0584`.

---

## F. The new machine's own obligations

1. **Size pins.** None moves: no field is added to `am_drive_t`, `am_memory_t`, `am_chipset_t`, `am_machine_t`, `am_bus_t`. Gate 3 confirms by building the pins as they stand (`src/hal/rpi4/main.c:252-255`, `tests/machine/test_disk_drive.c:1411-1434`).
2. **`am_chipset_state_equal`** and **the barrier hash** are unchanged (no state). The barrier pins (`tests/check_smp_barrier.sh`) are regenerated only if an acceptance output changes (it must not: section D); the file-pin TABLE (`R0549_PINS`) moves the pins of the files this release changes, each previous value kept on its line: new `src/machine/am_memory.c`, `src/machine/am_drive.c`, `include/aminds/am_memory.h` (if its comment is annotated); Reference `reference/src/machine/am_drive.c`, `am_memory.c`, `am_pointing_model.c`, `reference/include/aminds/am_pointing_model.h`, `am_memory.h` (if annotated), `reference/MANIFEST.sha256`, `reference/README.md`, and the tenth patch joins the table "first changed by R0584". Gate 3 reads the table and moves exactly what the checker names.
3. **CS7 (the OFF preprocessed identity, `releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh`)** checks EVERY `src/machine/*.c` against 09558f1d plus the declared hunks. `am_memory.c` (B: new code) and `am_drive.c` (A: one statement) change preprocessed text, so this release's declared hunks are cut and applied last: `tests/host/declared/src__machine__am_memory.c.patch` and `.../src__machine__am_drive.c.patch`, the OFF-visible hunks only (comments are stripped by `-E -P`), cut against 09558f1d plus every earlier declared hunk. The script is AMENDED WHERE IT LIVES (a block of the form of its R0561 and R0565 blocks, annotated "R0584, ADR-0061 A4, ADR-0016 A2, RATIFIED <date> (<his words>): ..., Was: ... plus R0583's declared hunks"), not copied; the headers are comment-only and need no hunk.
4. **`check_cck_structure.sh --verify`** (D-A3.8, R0563) is expected to read **DIFFERS** on SC2 (`am_memory_read16`/`write16`: B changes the cia_for_cycle/resolve_cycle bodies inlined into them) and to hold on SC1 (A is in `am_bus_drive_pins_event`'s cold path, B/C do not touch `enter_one_cck`). The ELF base (R0583's F image, sha256 `798f7d63...`) was read with `nm` at Gate 0 and the check was NOT run (an estimate). **The reading is decided BEFORE the image is built, not read afterwards (Gate 2 finding 5):** the expected reading is SC1 holds and SC2 DIFFERS; a SC2 DIFFERS is ACCEPTED by this release, with the sitting's Spooky Town row (rule L, section J) as the arbiter; a SC1 DIFFERS, or any other function reading DIFFERS, is not expected and stops Gate 3. Gate 3 builds the candidate F image and records the script's output against this statement. **At the freeze (Gate 5) `check_cck_structure.sh`'s base MOVES to R0584's F Spooky image**, as it moved at R0583, R0561, R0582 and R0580 (the base ELF and its sha256 in the script and the register), and the tag `frozen-reference-r0584` and the "corrected ten times" sentence are recorded in the freeze record. The rollback image is `kernel8-r0583-shipped` (sha256 `2863b1049d986b1fa46c5f9f936d705fc3f4c6c2922d6fe3cac522008136c643`, CLAUDE.md item 1); the order after it is as CLAUDE.md item 1 gives it.
5. **`check_r0584_off_identity.sh`** (C): with `AM_CORES_USB_PAD2` undefined, `gcc -std=c17 -E -P -I reference/include` of `reference/src/machine/am_pointing_model.c` and of `reference/include/aminds/am_pointing_model.h` (through a one-line includer), blank lines removed, equal the same command on the BASE commit's files (`git archive <BASE>`, BASE the commit before the code commit, written into the script as R0578's is); the method of `releases/R0578_USB_Two_Players/tests/host/off_preprocessed_identity_r0578.sh` (which it does not edit), ONE base, no declared hunks. With `--objects` the Reference's `am_pointing_model.o` compiled `-O2 -g0 -ffile-prefix-map` is sha256-equal at base and at tree.
6. **Twin texts** (`tests/host/check_r0584_twins.sh`, R0563's `check_ipl_text.sh` shape): extracts from both trees and requires equal, statement for statement: A's latch statement; B's `cia_fold` function and the two call sites' texts (the early-out line of `cia_for_cycle` is asserted PRESENT exactly once in each tree, so removing it from both is caught: B-M8), except the declared form difference (the Reference's `cia_for_cycle` returns a pointer: `return NULL;` where the machine returns `-1`: ONE declared, exact substitution, required once in each tree, as R0565's D-A3.1); C's six `#ifdef AM_CORES_USB_PAD2` blocks of the .c file and the header's two comment lines, constants block and struct block. A mutant of each (one character) makes the check fail.
7. **Older Reference guards.** The ten corrections change the count: `releases/R0531`, `R0549`, `R0551`, `R0556`, `R0557`, `R0563`, `R0565`, `R0580` `tests/host/check_reference_correction_r*.sh` assert "plus 9 correction(s)" and "nine patches"; each is AMENDED WHERE IT LIVES to ten with the annotation "(R0584: was nine)", as R0580 did for eight to nine; `releases/R0580_Right_Edge/tests/host/check_reference_correction_r0580.sh` too (its header says nine patches and "base + nine = reference/"), and the CMake echo lines of R0563/R0565/R0580 T-REFGUARD ("nine patches"). `releases/R0540_Cores_Allocation/tests/target/reference_identity.out` is a RECORD of an older run (a frozen output file), NOT amended.
8. **`check_bus_discipline.sh`, `check_smp_flip.sh` (R-FLIP-SCAN), `check_input_boundary.sh`, `check_component_observation.sh` (rows with AM_CORES_USB_PAD2 views), `check_cores_structure.sh`** pass: A, B add no bus entry, no FP/SIMD and no cross-unit edge; C is in `reference/`, which none of them scans except `check_component_observation.sh`'s Reference rows, read at Gate 3 (if a row counts the Reference's pointing members, it is amended where it lives).
9. **The cores schedule** (Denise on core 1, the flip on core 2): the Oracle at epsilon = 0 with `AM_CORES` on the five titles of R0565's run (R0563 precedent), serial and cores.
10. **No FP/SIMD, no allocation** (`check_no_dynamic_allocation.sh`).

## G. The Oracle at epsilon = 0, and the games

Runner: `tests/host/oracle_r0584.sh <build-dir> <work-dir>` (R0565's `oracle_r0565.sh`, checks unchanged except the exporters, re-titled) from ONE build directory, with the PAD2 exporters for the titles whose script uses port 1 and the default exporters otherwise; `tests/host/run_game_r0584.sh` (R0565's `run_game_r0565.sh`) per game. The campaign's input scripts (text, this release's own) are copied into `tests/host/inputs/` from branch `research-games-campaign`'s `docs/research/games_campaign/scripts/` and R0565's `games-survey/inputs`; `docs/gate0/tools/jobs.txt` is the table. One title at a time; rows and audio deleted once read; frames stay in the scratch run directory (never committed).

**What the Oracle can and cannot show (Gate 2 NIT 9).** A and B are applied identically to both trees (the twin check enforces text equality), so the Oracle at epsilon = 0 cannot detect an error in the RULE, only a divergence between the trees; epsilon = 0 itself is preserved (both trees change in the same statement). The independent evidence for the rules is the new host tests (written from the amendment texts) and the three titles reaching play; the Oracle PASS on those titles shows that the two trees agree, not that the rule is the hardware's.

**The acceptance set** (Manifest 17.8): *Workbench 1.3* 6,000 fields, *Capricorn One* 12,000, *State of the Art* 12,800: the machine against the corrected Reference, serial AND cores, frames, audio and F lines all EQUAL; the corrected Reference's F lines equal `golden/<t>/manifest.txt` line by line (the goldens' stages used). Also *Spooky Town* (18,500) and *Eon*'s disk A (5,700), as R0565 ran them.

**R0565's nine titles** (script as R0565): *Shinobi* 7,000, *Double Dragon* 6,000, *Pang* 9,000, *Toki* 9,000, *Lionheart* 1,300, *Arkanoid* 7,750, *Xenon* 4,500, *Turrican* 6,000, *Last Ninja 3* 16,000: Oracle PASS/PASS and F lines EQUAL to the unmodified machine's (Gate 0: 9 of 9 unchanged).

**The three titles the fixes free** (the acceptance of each correction, with the Oracle PASS at epsilon = 0 frames AND audio):
- *Crazy Cars II*, 5,000 fields: the machine differs from the base machine from field 949 (A: the motor turns on), reaches the title and the race; Gate 0: 3,725 fields changed from 949, PASS/PASS. Also the corrected Reference reaches it (the pair agrees).
- *Overlander*, 21,500 fields: differs from the base from field 2258 (B: the poem page ends), the game proceeds; Gate 0: 18,486 fields from 2258, PASS/PASS.
- *Live and Let Die*, 11,000 fields, with the PAD2 exporters: START THE GAME by fire on port 1, the briefing, the boat, LEG 1; Gate 0: PASS where the unmodified pair FAILS at field 4620.

**The regression list** (the Gate 0 list, the fixed set minus D and E; expected = unchanged against the unmodified machine's F lines, PASS/PASS; the campaign's C2 and A-D scripts):

| titles (fields) | expected |
|---|---|
| after_burner_ii 6000, altered_beast 6000, bubble_bobble 4000, bomb_jack 4500, batman_caped_crusader 11000, blood_money 12000, dan_dare_3 10000, die_hard_2 16500, first_samurai 16930, r_type_2 9950, samurai 10950, speedball_2 9950, strider 9950, wings_of_fury 15700, giana_sisters 9500, turbo_outrun 7600 | 0 F lines changed vs the base; Oracle PASS/PASS (Gate 0: 16 of 16 unchanged) |
| desert_strike 14000 | **0** changed with A+B+C only (Gate 0's 88 fields from 13150 were D's range halt alone: `d_cop_c_desert_strike`); Oracle PASS/PASS |
| rainbow_islands 10950 | **0** changed (D is out); the black screen stays; Oracle PASS/PASS (the shared model, as the campaign) |
| impossible_mission_2 18000 | changes from field 8501 with the PAD2 exporters (the script opens with "pad status 11" and uses port 1 15 times: the port-1 joystick being present, not another defect; Gate 0 `d_noenv`: 1502 fields from 8501 with NO fix at all); Oracle PASS/PASS. Additionally, compared against a BASE built with the macro (Gate 0's `d_noenv` method), **0** changed: A and B alter nothing on it. |
| super_hang_on 968 | NOT a Gate 3 row: Gate 0's script was rejected by the stock runner ("script: malformed: 20 mouse 0 20 10"); a script error, not a verdict. Gate 3 may add it if the script is fixed; the release does not depend on it. |

Gate 0 counted 34 completed titles of 35 rows (3 acceptance, 9 R0565, 23 `c_`; the 23rd, Super Hang-On, did not run). Gate 3 repeats the 34 on the real patch.

## H. Performance (host first; the board decides, section J)

- R0563 C-10's benchmark (`releases/R0545_Bus_CIA_Research/tools/bench_bus.c`; the new machine in the shipped posture: `am_machine_step` loop, trivial sinks, no hashing; ROM and ADF in place): median of at least five runs, the instrument's spread stated, `taskset -c 3`, interleaved, on *Workbench 1.3* (2,000 fields) and *Spooky Town* (6,000 fields): base `main` against R0584, and against form 2 of B (the fallback, section B).
- **Stop threshold: a slowdown above +3 %** on either title stops Gate 3 for a look before any board image is built (R0563's precedent). Recorded either way.
- Predicted, not measured (Gate 0 t3 section 3): A: none (the latch, cold); B: no instruction on a table hit, and the early-out replaces two compares in `cia_for_cycle`; C: none (host-only).
- The reason for the specified form: R0565's section 9 measured the ahead-of-the-loop form at +2.4 % and +5.0 %.
- **The hit path is verified by disassembly or SC2, not only by the bench** (section B, "Verification of the hit path"): the bench's spread is of the order of the effect, so a bench inside +3 % does not prove that the hit path is unchanged.

## I. The verify integration (how this release's checks join `verify`)

Gate 3 adds to `CMakeLists.txt`, placed after R0580's block (R0565's `R0565_TESTS` block is the model, `:2622-2636`, `:3814-3823`, `:5574-5605`):
1. `set(R0584_TESTS ${CMAKE_SOURCE_DIR}/releases/R0584_Games_Campaign_Corrections/tests/host)`.
2. For A and B, `foreach(r0584_t a_motor b_cia)`: `add_executable(test_camp_${t} ${R0584_TESTS}/test_camp_${t}.c)` linked `PRIVATE aminds_machine`, and `test_camp_${t}_ref` with `R0584_TREE_REFERENCE` against `aminds_reference`; plus `test_camp_a_motor_xd` (T-A10) against `aminds_machine_xd`.
3. For C: `aminds_reference_pad2`, `refexport_core_pad2`, `refexport_pad2`, `refexport_core_new_pad2`, `refexport_new_pad2` (section C), and `test_camp_c_pad2` (against `aminds_tp_machine`) and `test_camp_c_pad2_ref` (against `aminds_reference_pad2`).
4. `add_test` for every executable (names `camp_a_motor`, `camp_a_motor_ref`, `camp_a_motor_xd`, `camp_b_cia`, `camp_b_cia_ref`, `camp_c_pad2`, `camp_c_pad2_ref`, `camp_c_diff`) and for the scripts: `camp_twins` (`check_r0584_twins.sh`), `camp_off_identity` (`check_r0584_off_identity.sh`), `camp_refguard` (`check_reference_correction_r0584.sh`, the tenth patch's guard, R0580's harness extended in this release's own file), `camp_exporter_identity` (DISABLED, run by name at Gate 3, as R0578's: it builds two trees).
5. The `verify` target's `COMMAND` chain gains, after R0580's T-REFGUARD (`CMakeLists.txt:5737`), pairs of `echo "Running R0584 ..."` and `COMMAND $<TARGET_FILE:...>` for each of A, B, C in both trees, the diff, the twins, the off-identity and the T-REFGUARD; and the `DEPENDS` list of the `verify` target (`:6436`) gains the new executables.
6. The mutants (`tests/host/mutate_camp.py`), the goldens check, the Oracle, the games, the benchmark and the exporter identity are Gate 3 runs OUTSIDE ctest (registered DISABLED or run by name, as R0565's and R0567's are); their outputs are the Gate 3 record.
7. `tests/check_smp_barrier.sh`'s file-pin table, `tests/check_cores_structure.sh`'s CS7 (via the amended identity script) and `reference/MANIFEST.sha256` / `reference/README.md` are amended where they live (section F items 2, 3, 7; section E).
8. `verify` (cmake --build ... --target verify) PASSES at the code commit and at the freeze; the Gate 3 record states the exit code and the clean-clone verify at the freeze (as R0583's).

## J. The board (outline only; Bare-Metal Target Validation is Francesco's alone)

Two rows (his Q8 a; `docs/gate0/sitting_plan.txt`, which holds the failure modes and how each is shown distinguishable on the PC before an image is delivered). Kernels and sha256 are written at Gate 4, the images built at Gate 4 in `/home/francesco/aminds-target-images/`, one folder per kernel with its `config.txt` and `SHA256SUMS`.

| kernel | log name | result to check |
|---|---|---|
| `kernel8-r0584-f-spooky.img` (image F, *Spooky Town* in the drive) | `r0584_f_spooky.log` | rule L: `lead_min_us >= -5000` in every window (`rule_l_reader.py`); `throttled` 0; `ratio` 100; picture and sound as usual. Mandatory: B changes the shape of `am_memory_read16`/`write16` (F item 4). |
| `kernel8-r0584-shipped.img` (*Workbench 1.3*) | `r0584_wb13.log` | the board Oracle (`board_compare`) PASS against the host run of the same machine; the only row that sees a compile or board error in the CPU's access path (B) and the motor latch (A: Workbench loads from the drive). |

The expected `check_cck_structure.sh --verify` reading (SC1 holds, SC2 DIFFERS accepted) is fixed in section F item 4 before the image is built; at the freeze the script's base moves to the `kernel8-r0584-f-spooky.img` ELF. The rollback is `kernel8-r0583-shipped` (sha256 `2863b1049d986b1fa46c5f9f936d705fc3f4c6c2922d6fe3cac522008136c643`).

Crazy Cars II, Overlander and Live and Let Die are NOT rows: the PC decides them (the Oracle PASS); C does not change the board's code. Nothing else. His rule (2026-11-21): the minimum, only what the PC cannot decide.

## K. The order of work at Gate 3 (after the blind Gate 2 and his ratification)

0. The ratified texts are written into `docs/adr/` (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4), with the annotations of each text's table; the CC-49 id is reread.
1. Tests first, A to C, written from the texts. Fail-first on `main`: the new behaviours fail, the regression guards pass; recorded.
2. The change, both trees: A and B in the machine and (by the patch) the Reference; C by the patch; the manifest, the README row, `check_reference_correction_r0584.sh`; the twin check; the identity checks, the declared hunks and the pins; the older guards' counts. Then `verify` PASSES.
3. The mutants: every killed (the equivalent ones recorded as such).
4. The goldens check (D): unchanged. A difference stops the Gate.
5. The Oracle (G), serial and cores; the games and the regression list, described in words.
6. Performance (H): under +3 %, or stop.
7. The board images (J) and `check_cck_structure.sh`'s reading; the record; the Italian run sheet.

## L. The register rows (written at the freeze) and the text of R-AUD-DATPEND

- From A: C-DM11' (annotation of C-DM11's row), **R-DM-MTR-PREV** (new).
- From B: **CC-49** (the corners as UNMAPPED), **R-CIA-CORNER-00**, **R-CIA-CORNER-11**, **R-CIA-NODE014B-PATTERN** (new); H-M2's three rows annotated.
- From C: none. R-DM-GAMES gains "A, B, C corrected".
- **R-AUD-DATPEND** (E, out of the release; written into `SIMD_PATHS_MILESTONE_STATE.md`'s register by the freeze step, NOT by this Gate). Text (verbatim in `docs/gate1/adr_amendments.txt` section E):

  > **R-AUD-DATPEND** | the audio data word latched by a CPU write to AUDxDAT before a DMA stop is KEPT across the stop and consumed at the next DMA start (ADR-0029 D1/D2, ADR-0041 :293-299, R0432 G7(c)) | convention | trigger: an A500 trace of "AUDxDAT write, DMA stop, DMA start", or his admission of WinUAE's `dat_written` rule (`audio.cpp:2433-2436`, with its other clears at :1876, :1897, :2404; NOT the same rule as the scratch trial "clear `datpend` at 000->001") as evidence for a declared convention | owner: the milestone release flow | *Impossible Mission II* waits on an interrupt that fires when DMA restarts with a stale latched word; the scratch trial is Oracle-clean on the title (PASS 18,000 fields) and MOVES the acceptance set (*State of the Art*: 11,071 of 12,800 fields from 432; *Capricorn One*: 10,924 of 12,000 from 1076), i.e. every golden. The HRM (node00E4, node00E5, node00F2) does not say a latched word is discarded or kept, and Figure 5-8 (not in the text corpus) is read in ADR-0029 D2's ratified table as today's behaviour. Not in R0584 (his Q5 a, "a: sì, resta aperto").
