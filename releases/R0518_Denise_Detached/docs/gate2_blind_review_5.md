# ADR-0066 revision 5 — blind Gate 2, attempt 5 (2026-10-03): FAIL on one clause

Reviewer: a fifth subagent (Opus). The one-line case traced exact on host and cores; K2–K7 and the minors met. One blocking finding, five conditions, six minors — all applied in revision 6 the same day.

## Dispositions (the author's, 2026-10-03) → revision 6

| finding | disposition |
|---|---|
| **L1** at a k-line boundary on cores the wait reached only S−1, so which barrier merged which lines — and its hash — depended on the schedule; the text gave three readings | accepted — the boundary waits until Denise has ended every serial ≤ S+k−2; its first barrier merges exactly the unmerged lines ≤ S+k−2 (`due`, plus `last` if it is S+k−2's); the others merge nothing; cost ≤ k−1 replays, normally none; T5 gains a deferred-schedule run |
| M1 the row path on cores: storage, reset, deadlock, check (5) | accepted — a row ring owned by Denise, outside the reset's reach; the bus iterates it by serial through `am_bus_deliver_rows` (check (5)'s predicate kept; `am_chipset_display_line` retired for the new machine); Denise never blocks on the ring; rows released undelivered without a sink |
| M2 CPU entries stamped 0 in a record whose first executed clock is 1 were dropped | accepted — applied before `den_tick(1)`, as the Reference applies them from clock 1 |
| M3 the barrier loop over serials | accepted — D6 |
| M4 stale "pending delta" text | accepted — D1 (c), Amends, spec |
| M5 Amends: D1 (3)'s delivery, D5's assertion, ADR-0054's mechanism retired | accepted |
| minors | accepted (the reset scan cited; (13), (14), (17) precise; a reset-only serial counts as ended when processed; the `BPL1DAT` side array's capacity; no sink → rows released; R-SK12's row decided) |

---

## The report, verbatim
VERDICT: FAIL

This is my recommendation for Francesco's approval; it does not pass the gate. No repository file was modified. There is one blocking finding (L1). The fix is a single clause, and the rest of revision 5 holds.

PRIOR FINDINGS:

| # | Status | Evidence |
|---|---|---|
| J1 one pending delta merged a line early | PARTIALLY MET | The 1-line case is now exact on the host and on cores. Host trace: at clock 0 of S+1, `enter_one_cck` replays S (`due` := S−1, `last` := S). Then barrier S (`am_machine_line` am_machine.c 880–886 → `line_barrier`) sees `last` later than S−1 and merges `due` = S−1. A read in S+1 therefore sees only lines ≤ S−1, and S merges at barrier S+1. That is §17.6's residual exactly. On cores the record for S+1 is not closed at barrier S, so `last` is at most S and the merged set is the same. The k-line case still depends on the schedule on cores (L1). The host's k-line set (≤ S+k−2 at the boundary, S+k−1 at barrier S+k) does match §17.6's "barrier N+1 = first step boundary after line N+1's last clock". |
| K1 sink boundary on cores | PARTIALLY MET | Host: met. The replay precedes the hook at `am_bus.c` 176–188, and after a reset there is no hpos-0 row to deliver (line M−1 went out at clock 0 of M; the post-reset line goes out at clock 0 of M+2). Cores: underspecified (M1). |
| K2 ADR-0037 D5/C3 in Amends | MET | §Amends; the Scope line now names it. |
| K3 `on_frame` suppression on cores | MET | D3. The predicate is correct: `den_emit` (am_chipset.c 9144–9148) stores a period on every tick, so `units` = 0 only after a reset at 226. |
| K4 reset-only digest, serial origin, R0517 superseded, D1 (1) entry | MET | D6 and D1. Release document line 59–62; spec line 1. D1 (1) entry rewritten (but see M5). |
| K5 29 as headroom | MET | D1, R-DN1. |
| K6 R-DN4 constraint | MET | D2, "Records in flight", and R-DN4. |
| K7 reset stamped before `am_timing_reset` | MET | D1 (c). Confirmed: am_machine.c 159 calls `am_timing_reset` first. The /KBRST-inside-`on_frame` case is noted (main.c 2415). |
| m spec revision note | MET | Spec header and release document both say revision 5. |
| m "at least 577–1,155" | MET | D2. |
| m empty reset-only record at pre-attach reset | MET | D1; refexport.c 267 then 281. |
| m D5 debug assertion | MET | D6, structural argument (see M5). |
| m R-SK12 row 86 | PARTIALLY MET | Row 86 still says "decides there whether the taps move". No decision is stated. |
| m rewound `cck` across `am_machine_line` | MET | R-DN4, for R0520. |

BLOCKING FINDINGS:

L1. D4 (and spec §4): at a k-line boundary on cores, which barrier merges which lines depends on the schedule, so the barrier hashes do too.
- **What is wrong.**
  - D4's rule says barrier S waits only until every serial ≤ S−1 is replayed. It then merges "`due` alone" if `last` is later than S−1, or `due ∪ last` if `last` is S−1.
  - At a boundary closing S..S+k−1 (k ≥ 2), Denise on cores can be anywhere from S−1 to S+k−1 when barrier S's wait is satisfied. Barrier S then merges the fold up to wherever she happens to be.
  - So the lines merged at barrier S vary from run to run, and so does its hash ("the delta merged at that barrier", D6). The host's barrier S merges everything up to S+k−2.
  - The final `CLXDAT` after the k barriers is the same either way (OR commutes, one reset key). The per-barrier hashes are not.
- **The text contradicts itself.** "Merges exactly the unmerged lines with serial ≤ S−1" cannot hold on the host, where `due` already folds S..S+k−2 together with S−1. Yet the same paragraph states "the first merges the fold of the lines up to S+k−2". The Amends D1 (1) entry ("waits for the replays up to its line") is a third reading.
- **Why it is blocking.** §4.4 (scanline determinism is never traded) and ADR-0063 D5: the board's hash is checked against the host's, and a two-run difference is a blocking defect. This is the defect class J1 was blocking for.
- **Fix (one clause, in D4, spec §4 and Amends D1 (1)).**
  - A boundary closing serials S..S+k−1 waits, before its first barrier, until Denise has ended every serial ≤ S+k−2.
  - Its first barrier merges exactly the unmerged lines ≤ S+k−2: `due`, plus `last` only if `last` is S+k−2. Its other barriers merge nothing.
  - For k = 1 this is the current rule.
  - State the wait's cost: up to k−1 replays at a k-line boundary, normally under one.
  - Add a core-schedule case to T5/T6: replays deferred artificially, hashes identical.

CONDITIONS:

M1. D3, Amends ADR-0044 D2: specify how rows get from Denise to the bus on cores. Revision 5 says the bus delivers "every row produced and not yet delivered", but four things are missing:
- **Storage.** The accessor returns one row, and the image is double-buffered (`den_line[2]`, `den_cur`). A replay two lines ahead overwrites an undelivered row. Also, `am_chipset_display_line(const am_chipset_t *)` cannot reach `am_denise_t`, which lives in `am_machine_t`. Name a row ring (depth, slot release, iteration by serial) and the accessor's new signature.
- **Reset.** The ring must be outside a reset's reach. A `RESET_INSTR` applied while replaying N "sets every `am_denise_t` field" and would wipe N−1's undelivered row on cores. D1 (c)'s "Denise finishes … delivery" should read "the bus has delivered".
- **Deadlock.** If Denise can block on a full ring, the bus must deliver rows while it waits at the barrier. Otherwise the L1 wait deadlocks.
- **Check (5).** Its predicate (check_bus_discipline.sh 249–255) allows `am_chipset_display_line(` only in `am_bus.c`. The delivery at the barrier runs from `line_barrier` in `am_machine.c`, so it must go through an `am_bus.c` function. Name it.

M2. D2's replay window drops inputs written at the timing's origin. In a record whose first executed clock is 1, a CPU-phase entry stamped hpos 0 is never applied, because the replay covers h = 1..226. That entry can be:
- a harness write after `am_machine_init` or `am_machine_reset` and before the first tick (e.g. test_denise_playfield.c 286 and following);
- a board bench write (main.c 2907, 3059);
- the stepping CPU's write after a /KBRST reset inside `on_frame`.

The Reference applies all of these from clock 1. Fix: CPU entries stamped 0 in such a record are applied, in order, before `den_tick(1)`. This also makes "never a dropped entry" true.

M3. D6, spec §2: the barrier loop must run over serials. Today `am_machine_line` iterates `cck/227` (am_machine.c 873–886). Make it step until the bus's open serial changes, then run one barrier per closed, non-reset-only serial in order. A reset-only serial gets no barrier; its digest goes into the next barrier's hash. State this; "the hashed `line_index` becomes the serial" alone does not define the iteration.

M4. Stale "one pending delta" text left over from revision 4:
- Amends D4 (b): "fold into one pending delta";
- D1 (c): "the pending delta and its keys included";
- spec §2: "merge the pending delta", "the pending delta and its keys".

Replace all of them with the two accumulators. The spec should also name the working delta of the line being replayed (a third buffer, or fold before the replay), which §1 omits.

M5. Amends completeness:
- ADR-0063 D1 (3)'s "delivers the line to presentation" (Denise → the bus delivers) is not amended.
- ADR-0063 D5's "a debug build asserts no other read" is replaced by a structural argument (D6); list it.
- The Scope line lists ADR-0054 among ADRs that "keep their arithmetic", yet its D1/D4 mechanism (pending run, flush, `am_chipset_denise_sync`) is retired for the new machine. Say so in Scope.

MINOR:
- D3 and Consequences still defer the mid-run `RESET` check to Gate 3. `releases/R0518_Denise_Detached/docs/reset_scan/README.md` already records 0/0/0 instructions and 0 rewinds; cite it.
- D7: (13)'s `clxdat` reset line moves to the bus's reset. (14) should name the accumulators' writers: the fold, the merge's clear, the reset. (17)'s guard becomes "no entry in the span"; spell it out.
- D4: define the wait's "ended the replay" for a reset-only serial (processed, no replay).
- The spec's `BPL1DAT` "side slot" has no stated capacity.
- With no sink attached (`bus->display == NULL`), say that produced rows are discarded, so a cores ring cannot fill.
- State R-SK12's disposition concretely in register row 86 (SCANLINE_SKELETON_MILESTONE_STATE.md).

Files reviewed:
- /home/francesco/projects/Aminds/docs/adr/0066-denise-process.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/specs/denise_process.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/R0518_Denise_Detached.md
- /home/francesco/projects/Aminds/releases/R0518_Denise_Detached/docs/gate2_blind_review_4.md
- /home/francesco/projects/Aminds/src/machine/am_machine.c
- /home/francesco/projects/Aminds/src/machine/am_bus.c
- /home/francesco/projects/Aminds/src/machine/am_chipset.c
- /home/francesco/projects/Aminds/tests/check_bus_discipline.sh
- /home/francesco/projects/Aminds/tests/check_denise_structure.sh
