R0570 Gate 2 - RESPONSE to the blind review, attempt 1 (BLOCKED), docs/gate2/blind_review_1.md (commit 1488958a)

Date: 2026-11-24. Branch r0570-gate0 at e5b46df5 + 1488958a (the .md renames and the review record).
Model: Opus 5.5 (the session in force; Gate 1 rework, a recorded rule-14 deviation, as revision 1).
Revised to revision 2: docs/adr_0091_draft.txt, specs/external_drives_machine.txt, R0570_External_Drives_Profile.md, docs/gate0_research.md, docs/gate0/sources_r0570.md. New: docs/gate2/domande.md (the one question, D-PBON).
No src/ change. One host run, under the timing lock (B-1 evidence, below), in a scratch copy outside the repository.

======================================================================
BLOCKING
======================================================================

B-1  PBON's path to SEL3*.                                          DESIGNED BOTH WAYS; HIS DECISION (D-PBON)
  The reviewer is right on every point: ADR-0061 A1's rows P5/P6 say "no hook, and none needed" for PB7
  (docs/adr/0061-drive-and-medium.md:1156-1157), so revision 1's "as E-DT1 does for PB7" cited a route
  that does not exist; PB6 moves on four paths, not one; the underflow and the pulse's fall happen inside
  am_chipset_tick's E tick before the drive compare; the CIA and the chipset may not call the bus; and
  R0561 (ADR-0022 A1) is a design dependency.
  Applied:
  - ADR-0091 D4.6 now carries both options in full, marked [his decision, D-PBON]; spec 5.5 specifies
    both at code level (5.5a.1-5.5a.9 and 5.5b.1-5.5b.4).
  - (a) THE PB6 WATCH, exactly the items B-1 (a) asks for:
      origin: hook site A (am_memory.c:755-757) extended to CIA-B CRA and TAHI writes, only with DF3
        attached; a new bus entry am_bus_drive_pbon_write raises the pins event at once (P7a, P7b) and
        arms the watch from a chipset query (the bus reads no CIA field); site B and attach recompute it;
        ADR-0022 annotated;
      consumption: while armed, the merged word also carries the next E tick; at a match the bus serves
        every due boundary first, then reads the pins once and raises the event if PB6 moved (P7c, P7d);
      anchor: raised after the E tick and after every boundary at `now`, so next_boundary_cck > now for
        every attached drive and rot_hold = next_boundary_cck - (now + 1) is in 0..111 (I-2 holds; the
        255 of the review cannot arise); the sub-CCK difference recorded as H-XD1, as H-DT1 for PB7;
      cost: DF3 unattached ZERO per colour clock (the watch never arms; site A tests ext[2] only on a
        CIA-B CRA/TAHI write); DF3 attached, PBON clear: zero; PBON set: one extra match every 5 colour
        clocks while it stays set;
      closure: P7 replaced by P7a (CRA), P7b (TAHI/one-shot start), P7c (underflow), P7d (pulse fall);
        check_drive_event_closure.sh's field set extended (cra, ta.pb_toggle, ta.pb_pulse; two new
        pins-event sites; a clause on the watch's writers);
      R0561: the release that lands second makes the watch's read exact under the lazy CIA (R0561's
        exact-copy pins read, r0561-gate3 am_chipset.c:3505-3513, or its horizon at 1 while armed),
        measured at its Gate 3; R0561's row annotated.
  - (b) A DECLARED CONVENTION WITH A TRIGGER, as B-1 (b) words it: a SEL3* edge made by timer A alone is
      not an event; DF3's motor latch and step are taken at PRB/DDRB/RESET only, from the live pins; DF3's
      work gate reads SEL3* live at its boundaries; a saturating, hashed counter of CIA-B CRA writes with
      PBON set while DF3 is attached is the trigger (register row R-XD-PBON); cost zero per colour clock,
      one pins read per DF3 boundary while DF3 spins.
  - Rejected and recorded in the Alternatives: a per-colour-clock PB6 poll (breaks D4.7), a CIA callback
    into the bus (check_bus_discipline.sh).
  - The question to him: docs/gate2/domande.md (Italian, neutral, the recommendation marked).
  EVIDENCE: DOES SOFTWARE SET CIA-B CRA PBON? (asked before grading either cost)
  - Static: the ROM (read in place) carries no absolute reference to $BFDE00 (CIA-B CRA); it reaches
    CIA-B through a base register (four `lea $BFD000,An`-shaped references) and register offsets, so a
    byte scan cannot answer the question. Recorded as inconclusive. Counts only; no ROM bytes kept.
  - Dynamic [MODEL]: a scratch copy of src/machine and include/ at r0570-gate0 (outside the repository,
    /home/francesco/aminds-build/r0570-pbon/) with ONE probe hook added to am_cia_write's CRA and CRB
    cases (docs/gate2/pbon_probe/am_cia_probe_hook.diff.txt); x_pbon_probe (pbon_probe/x_pbon_probe.c.txt)
    steps the new machine from power-on with Kickstart 1.3 (sha256 ee05862d...c113ca53, read in place) and
    one ADF in DF0 (read in place), counting every CRA/CRB write per CIA and those with bit 1 (PBON) set.
    PBON is stored only in CRA/CRB and written only by a CRA/CRB write (am_cia.c), so the count is
    complete for the paths each run executes. Run 2026-11-24 08:16 under
    `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19` (the lock and nice were on the invoking
    command, `TMPDIR=/home/francesco/aminds-build/tmp flock -x /home/francesco/aminds-build/.timing.lock nice -n 19
    ./run.sh`; pbon_probe/run.sh.txt is the script it ran, which holds no flock itself; the counts do not
    depend on timing. Note of 2026-11-24, Gate 2 attempt 2 N2-5), output
    pbon_probe/pbon_probe_out.txt:
      title (fields)              CIA-B CRA writes  with PBON   CIA-B CRB writes  with PBON   CIA-A CRA/CRB with PBON
      Workbench 1.3 (6,000)       0                 0           11,789            0           0 / 0
      State of the Art (12,800)   1,628             0           201               0           0 / 0
      Capricorn One (12,000)      5,506             0           227               0           0 / 0
      Eon A (6,000)               3                 0           4,085             0           0 / 0
    RESULT: NO run sets PBON on any CIA. Kickstart 1.3's boot to the Workbench writes CIA-B CRA NEVER.
    LIMITS, stated: only the paths these runs execute (no input, DF0-only profile, so trackdisk's paths
    for an attached DF1-DF3 are not exercised); a static proof over the whole ROM was not made (the
    byte scan is inconclusive, above); the games of R0565's survey were not run.
  - A related fact already in the repository: Double Dragon and Shinobi set CIA-A CRA = $57, PBON
    included (ADR-0022 Amendment A2.1). That is CIA-A's PB6, the parallel port's data line, not SEL3*;
    it shows that games do program PBON, on the other CIA.

B-2  The identification citation and SRC-DK1.                      APPLIED
  - ADR-0091 Context 3: node01AB cited only for the 32-iteration sequence (:20-32); node0111 for the
    labels and the inversion (:33-39); SRC-DK1 (ADR-0055 :384) NAMED and resolved by rule B-ii, item by
    item as the review lists (node0111 alone states the polarity; RKRM disk.h's raw bits at V37 grade;
    node01AB literal decodes an absent port as "Amiga standard"; [MODEL] Kickstart mounts).
  - D4.3 and spec 4.3 regraded: "RDY* low whenever the motor latch is off" is [INF].
  - The Amends table: ADR-0055 A2 restates SRC-DK1's row ("load-bearing from ADR-0091; resolved for
    node0111").
  - gate0_research.md G5 and M3 annotated in place (dated, "Fixed, not worked around.").

======================================================================
CONDITIONS
======================================================================

C-1  The two-selected decision through the bus.                     APPLIED
  ADR-0091 D5.2-D5.3; spec 4.4, 6.1, 7. The bus decides `deliver` in its dispatch and calls a new
  am_drive_word_boundary_ex(…, deliver); the drive gains no bus pointer and calls no am_bus_*; the bus
  increments twosel; the [DECIDE-G3] on the route is removed (one remains, on whether the serving test
  is an inline accessor, spec 7.1, which does not change the route); a suppressed unit's boundary COUNTS
  whether or not it is in the write branch, because writes are never suppressed (node01AA:76-78).

C-2  Hash coverage.                                                 APPLIED
  ADR-0091 D6.3, D7; spec 8.2-8.4. The external fold is exactly DF0's group-0 word (am_machine.c:1362)
  plus exactly its group-5 list (:1416-1420: chng, prev_pins, rot_hold, word, ..., recording, ...);
  under XD the line attaches unit taps for BOTH streams (the sector write and the track write), the unit
  folded first as one byte for units 1-3, DF0's fold unchanged; revision 1's "bits 63-62" removed (the
  fold is two 16-bit inputs, :1117-1118); entries for ext, drv_next, twosel, sel_pin, external, the
  machine's ext and D-PBON's fields; check_hash_coverage.sh (4) amended; a per-member perturbation test on
  ext[0].

C-3  A stale merged word fails loudly.                              APPLIED
  ADR-0091 D4.7; spec 6.2, 12.6. The invariant stated; every match and every recompute refuses an
  attached unit with next_boundary_cck < cck (AM_ERROR_NOT_INITIALIZED, propagated as I-4's refusal,
  am_bus.c:163-166); mutants dropping the recompute after a pins event, after an insert and after DRESB
  must fail.

C-4  Identity 12.1.                                                 APPLIED
  ADR-0091 D3.2; spec 12.1. Board images compared as objcopy -O binary images (src/machine and
  include/aminds use no __LINE__ or __FILE__: grep at 2b1a3c27, none); host machine objects after
  objcopy --strip-debug; the stripped refexport and refexport_new binaries added; no cpp -E text claim.

C-5  The exporter's --profile is taken.                             APPLIED
  ADR-0091 D8; spec 10. A new option, --machine-profile, in refexport_xd only; refexport_main.c and
  refexport.h added to the scope; per-unit medium pairs and `inserted` with R0525's rule per unit.

C-6  src/hal/.                                                      APPLIED (the first fix)
  The one file named everywhere: ADR-0091 Scope and D3.4 and D9, spec 1.3 and 11, the Release Document's
  Scope and Native USB dependency line (one line of src/hal/rpi4/CMakeLists.txt, a textual merge with
  Native USB's own options).

C-7  Amends and alternatives.                                       APPLIED
  The Amends table names ADR-0055 D2 row "SEL0* = 1", D3 and SRC-DK1, and ADR-0022 (D2; and, for D-PBON
  (a), CRA/TAHI as drive events; A1's rebase obligation). The Alternatives record where the sense is
  composed, where the hash goes, the PBON route, where the suppression lives (and the schedule, the
  profile's variance).

C-8  Pass conditions for 12.6 and D1.3 (b).                         APPLIED
  ADR-0091 D1.3 (b); spec 12.7 (renumbered); Release Document acceptance 4: the four pass facts as the
  review lists them; figures recorded, not asserted; the DF1 medium named (Eon (The Black Lotus) disk B,
  the 2026-11-16 run's); nothing written to a card or a committed file but counts and hashes.

C-9  Questions for Francesco.                                       APPLIED
  ADR-0091 "Questions": D-PBON; docs/gate2/domande.md.

======================================================================
NOTES
======================================================================

N-1  APPLIED. sources_r0570.md: the sweep re-run as LC_ALL=C /bin/grep -a (same lists), and tables for
     PBON, identification, daisy, DRESB, INDEX, DKRD; the P1 mechanisms also rest on ADR-0055's and
     ADR-0061's sweeps, said so.
N-2  APPLIED. gate0_research.md G1 and ADR-0091 Context 1: [INF], with node00FB's "Not all select lines
     may be implemented" (:35) quoted.
N-3  APPLIED. ADR-0091 Context 2 cites RDY- (:33-35) and CHNG- (:89), and says "only" is ADR-0055 D2's
     ratified reading.
N-4  APPLIED. Context 8 and gate0_research.md section 9: [HOST-T], and +0.3 % within the base's 0.28 %
     spread, read as "not measurable".
N-5  APPLIED. Spec 4.1 cites am_drive.h:240-249.
N-6  APPLIED. sel_pin set per unit by am_drive_init_unit for every unit, attached or not (spec 3.2, 4.1;
     ADR-0091 D4.2).
N-7  APPLIED. twosel (and pbon_sel3) saturate (ADR-0091 D5.3; spec 7.2, 5.5b.3).
N-8  APPLIED. The light read deferred to P3 (ADR-0091 D6.2; spec 9.3).
N-9  APPLIED. 12.9 is an obligation (spec 12.9; ADR-0091 acceptance 6); the hunk check release-local,
     retired at the freeze (spec 12.10).
N-10 APPLIED. ADR-0091's Model line and the Release Document's Gate 4 row record the reading: rule 13's
     bullets are the rule; Gate 4 on Sonnet unless a finding escalates.
N-11 APPLIED. ADR-0091 D5.4: M4 b's cost is [INF].

======================================================================
RENUMBERING (a finding of the COORDINATING SESSION, not of the review)
======================================================================
R0570's ADR is ADR-0091, not ADR-0090. ADR-0090 is R0568's (Native USB Input P3, the enumeration),
RATIFIED 2026-11-23 (releases/R0568_USB_Enumeration/docs/adr_0090_draft.md on r0568-gate0; CLAUDE.md
item 1 on main). Revision 1 took the number from docs/adr/ at 2b1a3c27, which did not carry R0568's.
Applied in this revision: docs/adr_0090_draft.txt renamed by git mv to docs/adr_0091_draft.txt; every
"ADR-0090" meaning R0570's ADR changed to "ADR-0091" in the R0570 files, Aminds_Strategic_Roadmap_v2.4.md,
docs/roadmap_v2_4_covering_note.md, EXTERNAL_DRIVES_MILESTONE_STATE.md and CLAUDE.md; every reference
meaning R0568's ADR-0090 left as it is (CLAUDE.md item 1's "ADR-0090 RATIFIED 2026-11-23";
NATIVE_USB_INPUT_MILESTONE_STATE.md). The review record docs/gate2/blind_review_1.md is kept as received:
its "ADR-0090" and "adr_0090_draft.txt" name the file reviewed, which is now docs/adr_0091_draft.txt. In
this response, the review's file:line citations of "adr_0090_draft.txt" read as adr_0091_draft.txt.

======================================================================
NOT CHANGED
======================================================================
Everything the review's "Checks that passed" lists stands as written.
