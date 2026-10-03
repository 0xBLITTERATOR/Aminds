# ADR-0066 revision 6 — blind Gate 2, attempt 6 (2026-10-03): FAIL on one clause

Reviewer: a sixth subagent (Opus). The wait is now exact on every schedule, at k = 1 and at k lines, deadlock-free; M2–M5 met. One blocking finding (what the first barrier hashes), seven conditions, five minors — all applied in revision 7 the same day.

## Dispositions (the author's, 2026-10-03) → revision 7

| finding | disposition |
|---|---|
| **N1** the first barrier hashed the pre-filter set; with a reset in a serial later than S+k−2, Denise may or may not have cleared the accumulators before the merge, so the hash depended on the schedule | accepted — the first barrier hashes the set it ORed into `clxdat`, after the reset filter (D4, D6, spec §4) |
| P1 Amends contradicted D3 on the accessor | accepted — ADR-0044 D2's call site is `am_bus_deliver_rows`; ADR-0037 D5's accessor is replaced by the ring slot; C3 is the `on_line` call on host and cores |
| P2 checks (5) and (7) | accepted — (5) retargeted (declared under ADR-0044 C2); (7) carries the delivery function and the ring reader |
| P3 the seven test files; `main.c` has no call | accepted — R-DN2 names them and the test-only ring reader; the release document corrected |
| P4 two writers of the accumulators | accepted — mutually exclusive by a hand-off at the serial boundary |
| P5 the ring without a sink; depth on cores | accepted — `am_bus_deliver_rows` runs regardless; depth = the record queue's plus one |
| P6 R0517 §2 superseded; `am_line_attach`'s index and `lines_ended` in serials | accepted — D6, Amends, spec, release document |
| P7 `last`'s serial tag; the reset-only record's processing point | accepted — D4 |
| minors | accepted ("before clock 1's ENGINE entries"; the ring excepted from the reset; `on_frame` on cores; the spec's close rule; the Status line's annotation list) |

---

## The report, verbatim
VERDICT: FAIL

This is a recommendation for Francesco's approval, not a completed gate. I modified no repository file. Revision 6 fixes the wait itself: the merged set is exact on host and cores, at k = 1 and at k lines. One blocking finding is left, and it sits in what the first barrier hashes. It has a one-clause fix.

PRIOR FINDINGS:

| # | Status | Evidence |
|---|---|---|
| L1 (k-line wait) | PARTIALLY MET | **Without a reset, the merged set is the same on every schedule.** At the boundary closing S..S+k−1, the host has replayed S+k−1 inside the step, so `last` = S+k−1 and the barrier merges `due` (everything up to S+k−2). On cores Denise has ended either S+k−2 (merge `due` + `last`) or S+k−1 (merge `due`); both give "up to S+k−2". She cannot pass S+k−1, because record S+k is still open. k = 1 reduces to "up to S−1". **Deadlock-free:** Denise needs only closed records, and the bus delivers rows before it waits. **First barrier after a reset between calls:** the reset-only serial R is ≤ S+k−2, so the wait covers it; the merge is empty on both schedules and R's digest goes into that barrier. **Still open:** a reset in a serial > S+k−2 makes the per-barrier hash depend on the schedule (N1). |
| M1 (row ring) | PARTIALLY MET | Ring, release after `on_line`, iteration by serial, outside reset's reach and the no-deadlock argument are all stated (D3). Host depth 2 is enough: the replay and the hook share one `enter_one_cck` at hpos 0, so at most one row is pending, including inside a k-line step. Still open: Amends contradicts D3, check (5) becomes vacuous, check (7) clashes with retiring the accessor, and the seven tests that call the accessor (P1–P3). |
| M2 (entries at the timing's origin) | MET | Confirmed in the code: `enter_one_cck` (am_bus.c ~91–97) ticks the timing before the chipset, so the Reference's first `den_tick` after a reset is at hpos 1 and writes made at hpos 0 come before it. No ENGINE entry can be stamped 0 in such a record, because ENGINE phase exists only inside `am_chipset_tick`, which never runs at 0 there. Spec §3 orders these entries correctly (before clock 1's ENGINE entries). |
| M3 (barrier loop over serials) | MET | D6 and spec §2 define the loop over serials. Two gaps in the supersession list (P6). |
| M4 (stale "pending delta") | MET | No "pending delta" text left in the ADR or the spec; spec §1 names `clx_work`. |
| M5 (Amends completeness) | MET | ADR-0063 D1 (3) and D5 are listed; the Scope line says ADR-0054 D1/D4's mechanism is retired. |
| m reset scan cited | MET | D3 cites `docs/reset_scan/README.md`, whose figures match: 0/0/0 `RESET` instructions, 0 rewinds. |
| m D7 (13)(14)(17) | PARTIALLY MET | (14) and (17) are precise. (13) also covers `clxcon` (script lines 160–163), and D7 maps only `clxdat`. |
| m reset-only serial counts as ended | MET | Stated in D4 and spec §4. |
| m `BPL1DAT` side array capacity | MET | Spec §1 gives 64 slots and `AM_ERROR_CAPACITY`. |
| m no sink attached | PARTIALLY MET | D3 says rows are released, but not by whom. Today's hook is gated on `bus->display != NULL` (am_bus.c 176) (P5). |
| m R-SK12 row | MET | State file row 86 now records the decision. |

BLOCKING FINDINGS:

N1. D4, D6 and spec §4: the first barrier hashes the bits it takes before the reset filter, so its hash depends on the schedule whenever a reset falls in a closed serial later than S+k−2.
- **What the text says.** D4: "the first barrier's hash carries the merged bits". D6: "the delta merged at that barrier". Spec §4: "for each merged bit b, if key[b] > last_reset_key then clxdat |= bit; … its hash carries the merged bits". Read literally, that is the set taken from the accumulators, including bits the filter then drops.
- **Every reset clears Denise's accumulators.** D1 (c) says so for a machine reset; D2's "a reset sets every `am_denise_t` field" covers `RESET_INSTR`.
- **Trace with k = 1 and a `RESET` instruction in line S.**
  - Host: the replay of S runs inside the step. Its reset clears `due`, which held S−1, so the merge takes nothing and the hash carries nothing.
  - Cores, with Denise having ended S−1 only: she merges `due` + `last` = S−1's bits. Every one of them is dropped by the filter, but the pre-filter set is hashed. The two hashes differ.
- **Same defect with the board's /KBRST inside `on_frame`** (main.c ~2415, until R0520). The reset-only serial is S+k−1, beyond the wait's S+k−2, so whether it has been processed depends on the schedule. Even on the host, when Denise processes a reset-only record is not stated.
- **Why it is blocking.** §4.4 and ADR-0063 D5: a two-run difference is a blocking defect. This is the defect class L1 was blocking for. T5's RESET-plus-deferred-schedule run may or may not hit it, depending on where the reset falls.
- **The fix, one clause in D4, D6 and spec §4.** The first barrier hashes the bits the merge ORs into the live `clxdat`, that is, after the reset filter. In every case traced (RESET_INSTR at k = 1 and k > 1, machine reset inside `on_frame`, machine reset between calls) that set is the same on any schedule, and so is the state after the barrier. The alternative fix is to extend the wait to S+k−1 whenever S+k−1 holds a reset, but that costs a wait on the reset line.

CONDITIONS:

P1. Amends lines 163–164 contradict D3. They say the bus keeps its call site "through `am_chipset_display_line`, which now returns Denise's last replayed row", and that "the accessor returns the last replayed row". D3 retires that accessor for the new machine. Rewrite both entries:
- ADR-0044 D2: the call site is `am_bus_deliver_rows`, reading the ring.
- ADR-0037 D5: the accessor is replaced by the ring slot.
- ADR-0037 C3: on the host the slot is released after `on_line`, so the lifetime is the `on_line` call there too, not "one line time". Either state that, or keep the slot until it is overwritten.

P2. Two structure checks must follow the accessor's retirement.
- **check_bus_discipline.sh check (5)** (lines 249–255) "keeps its predicate" only vacuously. With no `am_chipset_display_line(` caller left in src/machine, it guards nothing. Retarget it: the ring's read function is called only in `am_bus.c`, and `am_bus_deliver_rows(` only from `am_bus.c` and `am_machine.c`. Record the change under Amends, because check (5) is ADR-0044's condition C2.
- **check_denise_structure.sh check (7)** requires the accessor in the header (script lines 66–69), yet D7 says "(7) unchanged". Say what (7) becomes.

P3. Seven new-machine test files, all linked against `aminds_machine` in CMakeLists.txt, call the accessor 15 times:
- test_audio_output (1)
- test_denise_playfield (2)
- test_denise_quiescence (4)
- test_denise_sprites (2)
- test_denise_trace (1)
- test_display_sink (3)
- test_interlace_timing (2)

Of these, R-DN2 covers only those in the six `am_chipset_denise_sync` harnesses; test_display_sink, test_interlace_timing and test_audio_output are not covered. Extend R-DN2 to the seven files and name what replaces the accessor, for example a test-only ring reader. Separately, the release document (lines 59–64) says `main.c` calls the accessor in "the board's bring-up stages". It does not: main.c:347 is a comment. Correct it (§6.4).

P4. On cores, the bus clears the accumulators at the merge while Denise folds them (`last` into `due`, then `last` := L) at the end of a replay. Two writers share the same state with no rule between them. If Denise finishes S+k−1 during the merge, the bus can clear S+k−1's freshly set `last`. State that the merge's read-and-clear and the fold are mutually exclusive, for example by a hand-off at a serial boundary. With that rule, both orders give the same result, as traced under L1.

P5. Two ring rules need stating:
- `am_bus_deliver_rows` runs whether or not a sink is attached. Otherwise the host's two-slot ring fills on a sink-less run.
- On cores the ring's depth is at least the record queue's depth plus one. Then "Denise never blocks on a full ring" is a theorem rather than an assumption.

P6. Two gaps in the supersession of R0517:
- R0517 `line_loop.md` §2 ("at each ended line … the merge") is also superseded: the merge happens at the first barrier only, and the row delivery and the wait come before the barriers. Add §2 to the list in D6, the Amends, the spec header and the release document.
- Define `am_line_attach`'s initial `line_index` (today `cck / AM_LINE_CCK`, am_machine.c ~810) and `lines_ended` in serials. Otherwise Gate 3's change to AMBAR1 is ambiguous.

P7. Define `last`'s serial tag after a reset (0 = none), which "`last` is S+k−2's" depends on. State the host's processing point for a reset-only record: synchronously, at `am_machine_reset`.

MINOR:
- D2: "before `den_tick(1)`" should read "before clock 1's ENGINE entries"; spec §3 already says so, and key order implies it.
- D2's "a reset sets every `am_denise_t` field" should add "the row ring excepted", as D1 (c) and D3 already do.
- D3: "At the wrap clock the replay's `on_line` precedes `on_frame`" holds on the host only; on cores `on_frame` is the bus's wrap.
- Spec §2: "or the serial's line changed" is undefined; say "at hpos 0 (a machine reset closes its record itself)".
- The Status line says the amendments "are then annotated in ADR-0063". Line 167 correctly adds ADR-0044 and ADR-0037; align the Status line.
- §6.4 checks that passed: the 577–1,155 figures (131,072 or 262,144 clocks ÷ 227) and ADR-0036's Liveness note (≈ 262,000 CCK, lines 1009–1011) are consistent. The 904-period first row is 226 × 4. ADR-0063 D4 (b)'s "line N−1 at barrier N" agrees with D4's labelling, so no amendment is owed there.

Files reviewed:
- /home/francesco/projects/Aminds/docs/adr/0066-denise-process.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/specs/denise_process.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/R0518_Denise_Detached.md (including commit 007e8255, made during this review)
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/docs/gate2_blind_review_5.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/docs/reset_scan/README.md
- /home/francesco/projects/Aminds/releases/R0517_Line_Loop/specs/line_loop.md
- /home/francesco/projects/Aminds/docs/adr/0063-scanline-barrier-and-merge.md
- /home/francesco/projects/Aminds/docs/adr/0036-blitter.md
- /home/francesco/projects/Aminds/src/machine/am_bus.c
- /home/francesco/projects/Aminds/src/machine/am_machine.c
- /home/francesco/projects/Aminds/src/hal/rpi4/main.c
- /home/francesco/projects/Aminds/tests/check_bus_discipline.sh
- /home/francesco/projects/Aminds/tests/check_denise_structure.sh
- /home/francesco/projects/Aminds/CMakeLists.txt
- /home/francesco/projects/Aminds/SCANLINE_SKELETON_MILESTONE_STATE.md
