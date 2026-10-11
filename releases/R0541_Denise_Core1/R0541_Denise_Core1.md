# R0541 - Components on Cores, second release: Denise's replay on core 1 (ADR-0080)

**STATUS: GATE 3 DONE 2026-10-11 on branch `r0541-gate3` (Opus 5.5, `gate-new-mechanism-implementation`; ten commits, `09558f1d` to this one; not pushed, not merged). The cores schedule is behind `AM_CORES` (default undefined; the four default and four option-configured images are byte-identical to the base); host `verify` 31,816 PASS 0 FAIL; the frozen suite against the ON machine 233/233; the Oracle at epsilon = 0 on the three titles; `mutate_cores.sh` 28/28 rows (the 25 mutants); an `rcm` FINDING (D10.6) reported, not a FATAL. NEXT: GATE 4 (Sonnet reads, host evidence only under S1), after Francesco reviews and pushes the branch.** See "Result of Gate 3" below. *(Before, STATUS: ADR-0080 RATIFIED by Francesco 2026-10-11 ("A-Q2: (a); A-Q1: sì a tutti i gruppi."; revision 2.1, commit `230f055f`): D1-D15 and A-Q1 (i)-(xliv) none struck, Amends row 16 included (ADR-0079 D2.6 (f) item (7) for the board deferred to R0542's K-image worst-field reading); A-Q2 = (a), O1 confirmed with the corrected wait target. GATE 2 DONE (attempt 1 FAIL on B1, attempt 2 PASS WITH CONDITIONS). NEXT: GATE 3 on Opus (`gate-new-mechanism-implementation`), on branch `r0541-gate3` (ADR-0080 D1.4: R0541 may merge to `main` at its freeze); first commit the delete-only E-LPROF step.)* Ratified text: `docs/adr/0080-denise-replay-on-core-1-cores-schedule.md`; `docs/adr_history.md`. Nothing in `src/` changed, nothing committed. *(Before, STATUS: GATE 2 ATTEMPT 2 PASS WITH CONDITIONS (Opus, blind, 2026-10-11: no BLOCKING, B1 closed, ADR-0079 D2.6 (f) (1)-(8) all MET, R-Q3-RETURN does not fire); CONDITIONS C-A..C-F APPLIED IN REVISION 2.1 (ADR-0080 PROPOSED revision 2.1 and the matching specification, Sonnet, in the Gate 1 author's role, text edits only); NEXT: FRANCESCO'S RATIFICATION of A-Q1 (i)-(xliv) and A-Q2 (`docs/a_q1_domande.md`), then Gate 3. *(Before: GATE 2 ATTEMPT 1 FAIL (Opus, blind, B1 + C1-C8 + N1-N10); REVISION 2 WRITTEN 2026-10-11.)* *(Before: GATE 1 WRITTEN 2026-10-11, ADR-0080 PROPOSED revision 1.)* *(Before: Q1-Q6 ANSWERED by Francesco 2026-10-11, all as recommended; GATE 0 WRITTEN 2026-10-11.)* Nothing is ratified here, nothing in `src/` changed, nothing committed. Base: `main` at `8763cebe` (`59c8fe54`'s `src`, `include`, `tools`, `tests`, root `CMakeLists.txt`, `docs/adr` and `reference` unchanged). Next: Gate 2 on Opus (`gate-architecture-review`), which records ADR-0079 D2.6 (f) (1)-(8) as met or unmet (R-Q3-RETURN is armed there), then A-Q1 to Francesco.)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11, 13). **Gate 0's dependency analysis (rule 10), recorded once: Gates 2 and 3 escalate to Opus; Gates 0, 1, 4, 5 stay on Sonnet; Fable only for a named Gate 3/4 finding.** Reason (rule 13): R0541 is the first release in which two cores write shared machine memory under a memory-ordering protocol, in which C runs on a secondary, and in which a liveness obligation with a real stop (R-Q3-RETURN) must be proved; it adds C11 atomics to `src/machine` for the first time and Gate 0 found three structural defects around the ratified text: F-A (the open row R-SK7-CORES, whose consequence for the Oracle's input is not stated), F-C and F-E (`docs/gate0_research.md` section 3). The case against (R0538 and R0539 ran on Sonnet with one blind Gate 2) and what would send a finding to Fable are in `docs/gate0_research.md` section 8. Q6 asks for confirmation only.

## Release definition (Manifest section 28.3)

- **Objective.** Put Denise's replay on core 1 (ADR-0079 D1) under the contract ADR-0079 ratified (D2-D5), by an ADR (ADR-0080, written at Gate 1) that decides everything ADR-0079 D2.12 and its carried notes left open; delete E-LPROF first (D6); prove on the host that the cores schedule's output equals the serial one at epsilon = 0; and, on the board, correctness (sitting (b)) and the tripwire (sitting (c)).
- **Expected outcome.** ADR-0080 ratified with the eight items of ADR-0079 D2.6 (f) met or the question returned (R-Q3-RETURN); the cores schedule behind `AMINDS_SMP_CORES` (default OFF, the OFF image byte-identical); the shared cells and layout; the Oracle at epsilon = 0 on the three titles; two cores runs identical at every barrier; the C worker and its checks; the hash image's refusal lifted after sitting (b) reads equal; the tripwire read on *Capricorn One* t = 185-200 with the bar `T <= 96,450`; R-DN4, C-0067-CORES, R-SK7-CORES, R-PRES-DEFER answered.
- **Affected subsystems (as proposed).** `src/machine` (`am_bus.c`, `am_machine.c`, `am_denise.c`, a new `am_cores.c`), `include/aminds`, `tools/refexport` (a cores mode), `tests/` (amended R12-R14 and the new proofs), `src/hal/rpi4` (the deletion; and, in the board release, `smp_entry.S`, a worker `.S`, two wrapper units, `CMakeLists.txt`, `board_hash.c`), ADR-0080, annotations to ADR-0066 D3 (and D4 if Q4 is (b)) and ADR-0079's release numbering, the state file and register.
- **Excluded.** Any other component on a core (presentation, Paula, the HAL halves: ADR-0079 D1.2, D8); any interrupt or the GIC; the next placement (chosen by the tripwire's write-side reading, D1.5); R-SMP-PREFETCH's comparison (D9); flipping the default of `AMINDS_SMP_CORES` (R-CORES-DEFAULT: a separate act, his); any Manifest or Roadmap edit.
- **Validation expectations.** Host: the whole `verify` unchanged with the option OFF and passing with it ON; the five proofs of `docs/gate0_research.md` section 5; the mutants of 4.8; the structural checks. Board: **Bare-Metal Target Validation by Francesco alone** (CLAUDE.md): sittings (b) and (c) with the pass rules of section 6 of the research record; the session stops and hands off at each.
- **Creation criteria (section 28.3).** An architectural decision modifies existing boundaries (the first shared writable machine memory across cores; ADR-0074 D8's "no C on a secondary" for one worker; possibly ADR-0066 D3 and D4); new acceptance evidence (the tripwire in board units).

## Result of Gate 0

1. **What ADR-0080 must decide, item by item** (`docs/gate0_research.md` section 4, each with the code evidence, the option space, a recommendation and what the Gate 1 ADR must bring): the shared-cell list and layout (4.1); the queue (4.2); the full-queue wait and its position (4.3); the boundary merge (4.4); the collision lock (4.5); Paula's processing points and both `den_defer` gates (4.6); the drains (4.7); the liveness proof plan, its predicates, Delta and the mutants (4.8); the wake protocol (4.9); the C worker, W1-W9 and the PMU pair (4.10); the default OFF and the refusals (4.11); the hash-image lift (4.12); the tripwire image (4.13); E-LPROF's deletion list (4.14); R-DN4's items and the rows that ride with them (4.15).
2. **Ten findings beyond ADR-0079's list** (section 3): **F-A** on a cores schedule `on_frame` never fires (the log's field marker is read from the timing at the append; the wrap's row cannot exist at the wrap clock), and the exporter, the Oracle's input, closes its field there: this is R-SK7-CORES and it needs a decision (Q2); **F-B** neither board sitting sees a pixel or a sample (the `[BH]` line folds barrier hashes) (Q3); **F-C** the display sink's attach and detach is a drain site ADR-0079 does not name; **F-D** every C11 read-modify-write on the board's toolchain is a call to `__aarch64_*` that the image's `-nostdlib` link cannot resolve (observed): the lock needs `-mno-outline-atomics`; **F-E** `am_denise_t` is at offset 16 mod 64 inside `am_machine_t`, between `drive` and `den_rec[0]`, both written by core 0; **F-F** the pool and the ring are fixed at the host's size, and a ring of 257 rows becomes 512 under the existing power-of-two assert (1,884,160 B); **F-G** `guest.c:1152` reads Denise's image from core 0; **F-H** the board drives `am_machine_step` while the deferred schedule's boundary lives in `am_machine_line_advance`, so `den_defer` cannot express a cores schedule; **F-I** both workers claim `smp_idle`; **F-J** the reset's drain makes `reset_end`'s open unable to refuse.
3. **Four proposals for Francesco's reading** beyond the questions: Delta = 100 ms and Delta_lock = 1 ms (1,487 x the measured p99 replay; 148 x after a 600 MHz throttle and a cold restart); the tripwire's minimum counted fields = 80 of each class (a window has 109; one extra print leaves 93; two leave 77) and the cross-check tolerance = 1e-3 (540 x the instrument's granularity, 1/50 of the effect it guards); a forced-wait pair of boots in sitting (b) whose delay makes core 1 the slower side, valid only if it shows waits; the 15 mutants of 4.8.
4. **Scope.** R0541 as ratified is one release with two board sittings and a stop. **Recommended: cut it in two** (S1): R0541 = ADR-0080, the E-LPROF deletion, the machine mechanism under `AM_CORES`, the host cores schedule and its proofs (no board image, no sitting); R0542 = the worker, the checks, the options, the hash image and sitting (b), the K image and sitting (c). The stop that can return the milestone is decided on the host, before a board minute is spent (Q1).
5. **Both protocol families applied** (research section 1): the search table with dispositions, the not-read list with reasons, the source-weighting table. 114 quotation checks, all present.
6. **What could not be verified** (research section 11): F-A is read from the code and was not run; the costs are inferred; the A72 itself is not the host's CPU.

## Gates

(Written for S1, which Francesco chose on 2026-10-11 ("Q1 S1"). Under S1 Gate 4 reads host evidence only; the two sittings are R0542's.)

| Gate | state | model | evidence |
|---|---|---|---|
| **0** - research | **DONE 2026-10-11** (this document; Q1-Q6 to Francesco) | Sonnet | `docs/gate0_research.md`, `docs/sources/` (`verify_quotes.sh`, 114 checks), `docs/q_domande.md` |
| **1** - specification + ADR-0080 draft | **DONE 2026-10-11** (PROPOSED, revision 1; A-Q1 listing 29 additions). **Revision 2 written 2026-10-11** after Gate 2 attempt 1 (A-Q1 (i)-(xl), 25 mutants, A-Q2 for Francesco). **Revision 2.1 written 2026-10-11** after Gate 2 attempt 2 (A-Q1 now (i)-(xliv); both questions are ready for Francesco) | Sonnet | `docs/adr_0080.md`, `specs/denise_core1_host.md`, `docs/prototype/` (P-FA, P-FD, P-WAKE; rev 2: P-FA rev 2, P-STEP, P-REPLAYTIME, P-HOSTCLOCK), `docs/sources/verify_quotes_gate1.sh` (239 checks, ALL QUOTATIONS PRESENT; was 153) and `verify_quotes.sh` (117; was 114) |
| 2 - review (blind) and ratification | **attempt 1 DONE 2026-10-11: FAIL on B1** (`docs/gate2_review_attempt1.md`; (7) unmet for the host as written, (6) met with conditions). **Attempt 2 DONE 2026-10-11: PASS WITH CONDITIONS** (`docs/gate2_review_attempt2.md`; B1 and C1-C8 closed or reduced to C-A..C-F; (1)-(8) MET, (7) for the board resting on Amends row 16 = A-Q1 (xli); R-Q3-RETURN does not fire). **C-A..C-F applied in revision 2.1** (Sonnet). **RATIFIED by Francesco 2026-10-11 ("A-Q2: (a); A-Q1: sì a tutti i gruppi.")**: A-Q2 (a), A-Q1 (i)-(xliv) none struck; **Gate 2 DONE.** No attempt 3 unless an edit goes beyond the six conditions | **Opus** (`gate-architecture-review`) | `docs/gate2_review_attempt*.md`, `docs/gate2_attempt1_evidence/` |
| 3 - acceptance tests and implementation | **DONE 2026-10-11** on branch `r0541-gate3` (ten commits; "Result of Gate 3" below). *(Was: next, not started; first commit the delete-only E-LPROF step.)* | **Opus** (`gate-new-mechanism-implementation`) | `src/`, `include/`, `tools/refexport`, `tests/`, the mutants |
| 4 - validation | not started; host evidence only under S1 (the five proofs, the Oracle at epsilon = 0 on the three titles, two cores runs identical); under S0 also Francesco's sittings (b) and (c) | Sonnet reads | `docs/gate4_*.md`, recorded outputs |
| 5 - freeze | not started | Sonnet | this document, the state file, the register, `CLAUDE.md` item 1 |

## Questions for Francesco

Each question has its explanation and a recommendation. The plain-Italian page is `docs/q_domande.md`.

**Q1 - How to cut R0541.** ADR-0079 and the state file put into one release: the ADR, the E-LPROF deletion, the machine mechanism, the host proofs, the C worker and its checks, the hash-image lift with sitting (b), and the tripwire image with sitting (c). Manifest 6.5 asks for the smallest correct step. Options: **(S0)** one release as ratified; **(S1)** two: R0541 = ADR-0080 + the E-LPROF deletion + the mechanism in `src/machine` under a compile option + the host cores schedule with all its proofs, **no board image and no sitting**; R0542 = the worker (assembly and C wrapper), its ELF checks, the build options and refusals, the hash image and sitting (b), the K image and sitting (c); **(S2)** three: as S1, with sitting (b) and (c) in two releases. Under S1 ADR-0079's rows that name "R0541's Gate 4" (R-GNG-TRIPWIRE's trigger, R-QUEUE-WAIT-READING, R-LPROF-COLD, R-LPROF-BESIDE, R-BAR-WRITESIDE, D10) move to the board release; ADR-0080 records it and the register is updated in the same pass. Branch discipline (R0539's precedent): the host release may be merged to `main` at its freeze because, with the option OFF, no image changes (proved by `cmp`); the board release lives on a pushed branch until sitting (b) reads equal. **Recommendation: S1.** Reason: the stop that can return the milestone to you (the liveness proof, a `FATAL` on a legal program) is decided by host evidence, so it is settled before any board image exists and before you spend a minute; the mechanism is checkable on this host's aarch64 CPUs; and two sittings with one worker and one build set do not need two releases (S2 adds gates for no separate decision). S0 is coherent and not wrong; it puts the host's and the board's obligations in one Gate 2 and Gate 3.

**Q2 - The end of a field (R-SK7-CORES).** On a cores schedule the row of a field's last line cannot exist at the wrap clock (the record has just closed), and the log marks a field's last row only if the timing is at (0,0) when the row is appended; so the drain never calls `on_frame` and the exporter (the Oracle's input) never closes a field. ADR-0066 D3 says that on cores `on_frame` is the bus's wrap and the field's rows reach the sink later, "stamped", leaving consumers to order by stamp; the exporter does not, and neither does the board's per-field present. Options: **(O1)** the bus writes the marker (`end_of_field`, `lace`, `lof`) into the record at the close, Denise copies it into the row, and **the bus waits once a field, at the end of the step that wrapped it, for the replay of the wrap's record**, then delivers the rows as the serial schedule does; cost one replay latency a field, about 154-181 cycles a line, inside the 15,142-cycle margin, a deadline-guarded barrier-time wait (ADR-0063 D1) of the boundary merge's kind; it amends the sentence of ADR-0066 D3 about the field's last row; **(O2)** rows stay late and every consumer partitions by stamp: the exporter's `F` line and AMROWS1 writer and the board's present change (the last line of a field would be drawn into the next), the machine adds no wait. **Recommendation: O1.** Reason: the machine proves its own output and no consumer changes; the Oracle's input stays the exporter you ratified; the cost is a fraction of a percent of the line. It is yours because it amends ratified text and adds a core-0 wait to ADR-0079 D2.6 (e)'s list.

**Q3 - The pixels on the board (R-BOARD-PIXELS).** Neither board sitting sees a pixel or a sample: the hash image's `[BH]` line folds the machine's state hashes, not Denise's rows; sitting (c) reads cycles. A core 1 that returned wrong colours with the right state would pass both. Options: **(a)** add to the hash image only a per-field row digest `[BF]` (the exporter's own frame hash: FNV over `(vpos, units, colour[units])` per line, per field), compared by `board_compare.sh` against the host exporter's `F` lines, with its self-test and a mutant (one wrong colour word); it touches ADR-0070's grammar and one tool and costs no timing (the hash image is not timed); **(b)** do not add it and record the gap as an accepted risk (the host proves rows; the board proves state). **Recommendation: (a).** Reason: ADR-0079 D2.1 requires the output to equal the serial schedule's "on host and board", and without it the board proves state only; it is the one place where a board-specific ordering bug in the row return would otherwise be invisible. The audio samples are unaffected by this placement (Paula stays on core 0) and are not added.

**Q4 - The collision lock or a lock-free form.** ADR-0066 D4 (ratified, kept by ADR-0079 as the one named exception to one-writer-per-cell) lets Denise's fold, a reset's clear and the bus's merge write the five accumulator words under one lock. On the board's toolchain a lock is a read-modify-write that needs `-mno-outline-atomics` on its unit (otherwise the image does not link; observed), plus a deadline `Delta_lock`, a named `FATAL` and two lock mutants; the cell is three 128-byte blocks that move between cores every line (an inferred 1.3-3 k cycles of the 15 k margin). Options: **(a)** keep the lock as ratified for the first form; **(b)** let ADR-0080 replace it by per-line deltas: Denise writes `{mask, keys[16]}` into a 256-slot ring (two bytes when no collision) and the merge folds the serials of its range on core 0; no lock, no RMW, no `Delta_lock`; the result is a function of the serial range by construction; it needs a differential test against the existing collision tests (the reset's clear may be redundant given the key filter, to be shown, not assumed) and **amends ADR-0066 D4 again**. **Recommendation: (a) for the first form, with (b) written in ADR-0080's Alternatives and opened as a follow-up if the tripwire reads `T` near 90 k or Delta_lock's proof is hard.** Reason: smallest change to ratified text; the cost is measured by the sitting you already want.

**Q5 - The pass rules of the two sittings, declared beforehand** (`docs/gate0_research.md` section 6). **Sitting (b):** hash image, *State of the Art*, two cold boots to at least 3,000 fields; PASS iff `board_compare.sh` prints `PASS over n fields` with n >= 3,000 on each, the two boots' `[BH]` lines are identical over the common prefix, no `FATAL` or `WARNING`, and (if Q3 is (a)) every `[BF]` equals the host's frame hash; plus **a forced-wait pair of boots** (a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles, so that core 1 is the slower side and the full-queue wait and the field wait run thousands of times) that must show the same stream **and** `fqw` > 0 and `ww` > 0 (a pair that never waited is INVALID, not a pass). **Sitting (c):** tripwire image, *Capricorn One* to `t` = 205 s on two cold boots (plus *State of the Art* to 180 s on one); all eight windows t = 185-200 valid (`late == fields`, `throttled` = 0 on every status line, **at least 80 counted fields of each class**, **the PMCCNTR/CNTPCT ratio of the P class within 1e-3 of the S class's**) and each window's mean of class P's busy `T` at or below 96,450; any window above or invalid returns the milestone to you with the capture. The two numbers in bold are declared here, before any capture exists, as ADR-0079 D5.4 requires; ADR-0080's Gate 1 may refine them, and any change is recorded and dated before the first capture. **Recommendation: yes.** Reason: a pass rule written after a number is read is not a rule; these are derived (research 4.13) and each is checked by a script with a self-test and mutants.

**Q6 - The model.** Gates 2-3 on Opus (Gate 2 a blind architecture review of ADR-0080, expected to run more than once; Gate 3 the implementation), Gates 0, 1, 4, 5 on Sonnet, Fable only for a named finding; or Sonnet throughout with one blind Gate 2 on Sonnet (as R0538 and R0539). **Recommendation: Opus for Gates 2-3** (rule 13; the dependency analysis is in research section 8). This is a confirmation: the decision is recorded above, as R0540 did.

## Francesco's answers (2026-10-11)

Verbatim: **"R0541: Q1 S1, Q2 O1, Q3 a, Q4 a, Q5 sì, Q6 Opus."** Every answer is the recommendation:
- **Q1 S1:** two releases. **R0541** = ADR-0080, the E-LPROF deletion, the mechanism in `src/machine` behind a compile option (default images byte-identical) and the host cores schedule with all its proofs; no board image, no sitting. **R0542** = the C worker, its ELF checks, the build options, the hash image with sitting (b) and the tripwire image with sitting (c).
- **Q2 O1:** core 0 writes the end-of-field mark into the record at the line's close, Denise copies it into the row, and once per field core 0 waits (deadline-guarded) for that row; a further amendment of ADR-0066 D3.
- **Q3 (a):** a per-field row digest `[BF]` in the hash image only, compared by `board_compare.sh` against the host's `F` lines (ADR-0070's grammar and the tool amended), with its self-test and a planted wrong colour.
- **Q4 (a):** ADR-0066 D4's collision lock kept as ratified (ADR-0079's named exception); the lock-free per-line delta ring recorded in ADR-0080's Alternatives, opened if the tripwire reads T near 90,000 or the lock's proof proves hard.
- **Q5 yes:** the pass rules of sittings (b) and (c) as written in Q5, declared before any capture (80 counted fields per class per window, the 1e-3 PMCCNTR/CNTPCT cross-check, the forced-wait pair INVALID if no wait ran).
- **Q6 Opus:** Gates 2-3 on Opus; Gates 1, 4, 5 on Sonnet.

**Next after Gate 0: Gate 1** (Sonnet) - done, below. R0542 is reserved for the board half (Q1 S1).

## Gate 2 attempt 1 and revision 2 (2026-10-11)

**Gate 2 attempt 1 (Opus, blind): FAIL on one BLOCKING finding.** **B1:** O1's once-per-field wait targeted only the wrap record; the exporter closes the field after the step (`refexport.c:519-528`), so the F line depends on how many post-wrap rows core 1 had replayed (run B: 789/147 serial, 624/312 under the cited rule; 3,916 of *State of the Art*'s 12,800 golden F lines are of this kind). C1 host deadlines, C2 two missing drain sites, C3 the lend, C4 the ON suite's stack, C5 T-LIVE-3's recipe, C6 four unlisted additions, C7 `[BF]`'s grammar, C8 the Gate 0 annotation; notes N1-N10.

**Revision 2 (Sonnet 5.5, `claude-sonnet-5-5`, in the Gate 1 author's role; nothing committed, `src/`, `include/`, `tests/`, `tools/`, `docs/adr/`, `reference/` untouched, nothing run on the board, no ROM, ADF or firmware byte):** B1 the wait waits for every record closed in the wrapping step (`den_serial - 1`), A-T corrected, T-FA and T-SINKS compare the exporter's F lines, mutant 23, P-FA re-run (`docs/prototype/p_fa_rev2.out`; the reviewer's outputs reproduced byte for byte), Gate 0 annotated in place, **A-Q2** for Francesco; C1 the host's own deadline rule (the worker's CPU-time clock, Delta_h 1 s, Delta_lock_h 100 ms, a progress watchdog, a host `FATAL` is a finding): **item (7) is recorded MET FOR THE HOST; for the board it stands on D10.3 with the K image's worst-field confirmation named as R0542's**; C2 `drain-window`, `quiesce`, the shutdown refusal (nine waits, mutants 24-25); C3 D3.6 the lend, Amends row 5 corrected; C4 `ulimit -s 65536` with a negative control; C5 the four-channel recipe (measured 1,170 lines; run B is the 585); C6 listed in A-Q1 (xxxv)-(xxxviii); C7 `[BF]` follows the exporter's F lines (D15.3); C8 done; N1-N10 applied. A-Q1 is now (i)-(xl). The Italian page `docs/a_q1_domande.md` is rewritten (shown to Francesco only after Gate 2 passes). **Next: Gate 2 attempt 2 on Opus.**

## Gate 2 attempt 2 and revision 2.1 (2026-10-11)

**Gate 2 attempt 2 (Opus, blind; configured effort high; no fallback observed): PASS WITH CONDITIONS, a recommendation for Francesco's approval.** No BLOCKING finding. **B1 is closed** (the reviewer re-ran the corrected wait: run B 789/147, run S 390/234, parked 12 x 312, identical to the serial schedule, and a partial-replay variant agreed on 12 seeds); C1-C8 closed or reduced to conditions; **ADR-0079 D2.6 (f) (1)-(8) all MET**, the board half of (7) accepted as R0542's named obligation **on condition that Francesco ratifies that reading as a named item**; **R-Q3-RETURN does not fire**. Conditions C-A..C-F and notes N-1..N-15 are in `docs/gate2_review_attempt2.md`.

**Revision 2.1 (Sonnet 5.5, `claude-sonnet-5-5`, in the Gate 1 author's role; nothing committed; `src/`, `include/`, `tests/`, `tools/`, `docs/adr/` and `reference/` untouched; nothing run on the board; no ROM, ADF or firmware byte).** Text edits only, each marked `[rev 2.1: ...]` in the ADR and the specification; the revision log of each carries a row 2.1.
- **C-A (host watchdog):** ADR D10.6 (d) rules (1)-(8): FAIL needs a worker that had work and burned Delta_h of its CPU; an idle worker with a stalled core 0 is classified on core 0; the middle case (some CPU, less than Delta_h) is INVALID; a worker blocked by harness code is a harness FAIL, never INVALID; repeats are bounded (a second INVALID on a quiet host is a FAIL, three attempts otherwise, never a pass); a failed clock read is the named FAIL `host-clock-read`. SPEC 3.8, 3.9 (g3) (now a classifier table plus one live case), 5, rule 11.
- **C-B (window):** the review's smaller change. `am_bus_present_window` is refused once cores are attached (`bus->cores != NULL`, kept after the stop); the `drain-window` wait is withdrawn (waits nine -> eight; D8.4 site 8 now a refusal; D8.2 row 7; mutant 24 reworded; T-RESET (e) rewritten). ADR-0072 D3's caller list and frozen check R16 (b) stand; the listing alternative is Alternatives 13; R0542 calls the window before starting the cores (D15.6).
- **C-C (frozen pins):** `tests/machine/test_disk_drive.c:1405` and `:1417` are listed in SPEC 8.2 and **amended where they live, under ON only** (recommended over option-off-only, Alternatives 14); "no frozen test is edited" corrected in D2.3, SPEC rule 12 and 6 (c), A-Q1 (xxxiv) and the Italian page.
- **C-D (delay / `rcm`):** link-time `-Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only` in the cores tests and `refexport_cores` only; CS10 gains the line (Alternatives 15).
- **C-E (A-Q1):** now (i)-(xliv): (xli) Amends row 16 and the board half of (7), with the consequence of striking it (Q3 returns); (xlii) the window refusal; (xliii) the amended pins; (xliv) the wraps; `started` is a plain flag; R-HOST-STACK and R-TEARDOWN are in (xxvi). The Italian page `docs/a_q1_domande.md` is rewritten to match and says plainly which answers send Q3 back (row 16, (xxxi), (xxxviii)).
- **C-F (counts):** seven gates; `mutate_cores.sh` 25/25; three `-D` sets (a test-only `aminds_machine_cores_check` is the third; T-QUEUE (d) also links it).
- **Notes taken:** N-1 (D3.6), N-2 (exact order for steps of at most 256 lines under cores), N-3 (line-advance equivalence), N-4 (T-WAKE-LAT asserts p90), N-5 (delay distribution), N-6 (a step after the stop is refused; a stalled machine stays started), N-8, N-9, N-10 (PUBLIC definitions), N-11 (`calloc` alignment), N-12, N-13 (`docs/gate0_research.md` annotation moved below its table), N-14 (A-Q2 cites run S and labels the cost claim [inferred]), N-15.
- **Checks:** `docs/sources/verify_quotes.sh` and `verify_quotes_gate1.sh` extended with a line for each new quotation (counts in the final report of the session).

**Next: Francesco answers A-Q2 and A-Q1** (`docs/a_q1_domande.md`; suggested "A-Q2: (a); A-Q1: sì a tutti i gruppi"). No attempt 3 is required unless an edit goes beyond C-A..C-F. Gate 3 (Opus) follows his ratification.

## Result of Gate 1 (2026-10-11, Sonnet)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`), as Gate 0's escalation decision and his Q6 "Opus" set it: **Gates 2 and 3 on Opus; Gates 1, 4, 5 on Sonnet.** Files: `docs/adr_0080.md` (ADR-0080, PROPOSED, revision 1; D1-D15, Alternatives, Consequences, Amends/Annotates, Register, A-Q1), `specs/denise_core1_host.md` (the implementable specification of Gate 3), `docs/prototype/` (non-normative; the scratch tree `/home/francesco/projects/r0541-g1-scratch/` was outside the repository and is deleted), `docs/sources/verify_quotes_gate1.sh`. Not touched: `src/`, `include/`, `tests/`, `tools/`, `docs/adr/`, `reference/`, the Manifest, the Roadmap.

1. **F-A is now run, not read** (`docs/prototype/p_fa.out`): on today's code a late-replay driver delivers the same 3,744 rows but calls `on_frame` 3 of 12 times (run B) and 2 of 12 (parked) against 12 on the serial logged schedule; the O1 prototype (the mark in the record, copied into the row, one wait for the last wrap record of the step) restores 12 at the same step indices, including the step that wraps two fields. Its committed form is T-FA (SPEC 3.1), written first and inverted by the commit that lands D7.
2. **F-D is worse than Gate 0 said** (`docs/prototype/fd_proto.out`): under the board's `-flto -nostdlib`, `-mno-outline-atomics` on the lock's unit, on the link line, or as a function attribute **does not link**; only the flag on every translation unit does. D5.3 recommends it image-wide under `AMINDS_SMP_CORES`; an RMW-free (Peterson) lock is in Alternatives with its trigger.
3. **A host limit, observed** (`docs/prototype/wake.out`): the `ldaxr`/`wfe` protocol runs in user space on this host, but a lost wake is hidden by the kernel's event stream; mutant 7 is killed structurally (D12.4).
4. **Two designs differ from Gate 0's proposal**: cell P holds `pub` only and the worker's cursor is `replayed_serial` (no `epoch`, no re-basing); the pool (256) and ring (512) are embedded compile-time constants.
5. **The 22 mutants** (Gate 0's 15, one reworded, 7 more), **Delta = 100 ms, Delta_lock = 1 ms** with their derivation, the Gate 2 checklist of ADR-0079 D2.6 (f) (1)-(8), and what R0542 inherits are in the ADR (D13, D10, D11, D15).
6. **A-Q1 lists 29 additions** beyond Gate 0's text and his answers, in five groups; a blind Gate 2 is asked to find any it missed.
7. **Not settled** (SPEC section 11): the transcript assumption A-T (the board's controller was not re-read at this Gate); the host is not an A72; the `AM_CORES_CHECK` mechanism's exact shape; the `FATAL` line's checker and the status enumerator's value (R0542); the image-size figure in `main.c`.


## Ratification of ADR-0080 (2026-10-11)

Given by Francesco on **2026-10-11** with the words **"A-Q2: (a); A-Q1: sì a tutti i gruppi."** (as received), on ADR-0080 revision 2.1 (commit `230f055f`) and the Italian page `docs/a_q1_domande.md`:

- **A-Q2: (a).** O1 is confirmed with the corrected wait target: at the end of a wrapping step core 0 waits for the replay of every record closed in that step (D7.4). Option (b), O2, is not taken.
- **A-Q1: sì a tutti i gruppi.** Every addition (i)-(xliv) is ratified as listed, none struck. That includes **(xli), Amends row 16**: ADR-0079 D2.6 (f) item (7) for the board is deferred to R0542's K-image worst-field reading; a worst replay above 1 ms is a defect, Delta is raised until the margin is back to at least 100, and a `FATAL` on a legal program in any sitting still returns Q3 to him (R-Q3-RETURN).

**Where it was applied** (local, uncommitted at the time of writing): `docs/adr/0080-denise-replay-on-core-1-cores-schedule.md` (created; the release-local draft `docs/adr_0080.md` bannered as history); the amendment of ADR-0066 D3 (two sentences) and the annotations of ADR-0080's "Amends / Annotates" in `docs/adr/0066-*` (also D4, Amendment A1, D2, R-DN4), `0069-*`, `0063-*`, `0067-*`, `0070-*`, `0072-*`, `0074-*`, `0075-*`, `0076-*`, `0077-*` and `0079-*`; `docs/adr_history.md`; the ledger rows and the register of `COMPONENTS_ON_CORES_MILESTONE_STATE.md`; `CLAUDE.md` item 1. **Not done, by design:** `src/`, `include/`, `tests/`, `tools/`, `reference/`, the root `CMakeLists.txt`, the Manifest, the Roadmap; the frozen-test amendments (`tests/machine/test_disk_drive.c:1405`, `:1417`) and E-LPROF's deletion are Gate 3's.

**Next: Gate 3**, on Opus (Gate 0's recorded decision; `gate-new-mechanism-implementation`), **on branch `r0541-gate3`**: the delete-only E-LPROF commit first (byte-identical default images, `cmp`), then T-FA second, the mechanism behind `AM_CORES`, the host cores schedule and its proofs, the 25 mutants. R0541 may merge to `main` at its freeze (D1.4). No board image and no sitting in R0541 (Q1 S1); R0542 is the board half.

## Result of Gate 3 (2026-10-11, Opus)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`), run as the `gate-new-mechanism-implementation` subagent (its frontmatter `model: opus`), as Gate 0's escalation (rule 13) and Francesco's Q6 "Opus" set it. Configured effort, read from the settings files and not assumed: `~/.claude/settings.json` `modelSettings` gives `claude-opus-5-5` `effortLevel: high`; this repository's `.claude/settings.json` has no model or effort key. The session saw no fallback. Branch `r0541-gate3`, base `d24ccda7`. The main checkout was not touched. Nothing was pushed, tagged or merged. Nothing ran on the board, and no ROM, ADF or firmware byte is in the tree or the evidence: the ROM and the diskettes were read in place, and only their hashes appear. `reference/` and `docs/adr/` are unchanged.

### Commits

| # | commit | what |
|---|---|---|
| 1 | `09558f1d` | E-LPROF deleted, delete-only (ADR-0079 D6.3, ADR-0080 D1.1). The default images are identical by hash and `cmp` (below). |
| 2 | `28bc0ef0` | T-FA in its "today" form and the shared harness, registered, passing on the base (`docs/gate3/t_fa_commit2.out`). |
| 3 | `4c16d9ff` | The cores types, layout and `_Static_assert`s under `AM_CORES`; the cores libraries; T-LAYOUT; the OFF preprocessed identity (CS7). |
| 4 | `e42eb5b0` | The queue, the eight waits, the drains, the publication, the collision lock and the stall record; T-QUEUE. |
| 5 | `434bce3d` | The end-of-field mark and the wrap wait to `den_serial - 1` (D7, A-Q2 (a)); T-FA inverted (`docs/gate3/t_fa_commit5.out`); T-MARK, T-MERGE, T-RESET, T-STALL, T-TEARDOWN. |
| 6 | `19af0c5f` | T-SINKS, T-SWITCH, T-LIVE (plus outline-atomics, un-instrumented and TSAN variants), T-WAKE-LAT. |
| 7 | `ac2b824c` | The exporter's cores mode (`refexport_cores`, `tools/refexport/rx_cores.c`) and the Oracle runs (`docs/gate3/oracle_cores.out`, `rcm_diag.*`). |
| 8 | `d518bfa0` | `tests/check_cores_structure.sh`, `mutate_cores.sh`, `run_suite_cores_on.sh`, the amended frozen assertions, the root registration and the specification's status row. |
| 9 | `cfabb574` | Mutant 14 is now killed on every run by a check-build assert at the hand-over (a test-authoring defect, below). |
| 10 | this commit | This section, the status line and the Gates row. |

### Results (exact)

1. **Default images byte-identical** (`tests/host/offbuild_identity.sh check` on the final tree, and `elprof_deletion_identity.sh check 09558f1d` at commit 1). All 16 hashes (`kernel8.img` and the ELF of the plain, ks, hash, probe, off-plain, off-ks, k-bar and k-fault configurations) equal `tests/host/baseline_hashes.txt`. A literal `cmp` against the base rebuilt the same day finds the plain, ks, hash and probe images and ELFs identical, and the base Kickstart image equals the recorded one. At commit 1 the 13 host objects are identical and the sweep is empty. `kernel8.img` sha256 and size: plain `7fbed399...` 631,348; ks `dee8ee0c...` 913,140; hash `029c7355...` 911,968; probe `087c2a3d...` 615,372; off-plain `ae1eafc8...` 609,028; off-ks `cd9eea6a...` 891,956; k-bar `63fd7788...` 939,148; k-fault `965d33bc...` 913,084. ELF: plain `c9953971...` 770,008; ks `2c315927...` 1,054,128; hash `3d263960...` 1,053,480; probe `c4dc9920...` 753,040.
2. **Host `verify` with the option OFF** (a clean clone, Release):
   - base `d24ccda7`: 31,521 PASS, 0 FAIL.
   - commit 1: 31,490 PASS, 0 FAIL. The 31 lines removed are R0537's E-LPROF block.
   - final `cfabb574`: **31,816 PASS, 0 FAIL, EXIT 0**.

   The +326 since commit 1, section by section: +3 in R0518's Denise structure check (the ON rows (5)(9), (14), (18)), +1 in R0524's observation check (row (7c)), and +322 for R0541's own sections:

   | R0541 section | PASS lines |
   |---|---|
   | T-FA | 26 |
   | T-LAYOUT | 8 |
   | OFF identity | 1 |
   | T-QUEUE | 12 |
   | T-QUEUE (d)(e) | 6 |
   | T-MERGE | 11 |
   | T-RESET | 33 |
   | T-STALL | 33 |
   | T-TEARDOWN plus its TSAN run | 13 |
   | T-MARK | 8 |
   | T-SINKS | 51 |
   | T-SWITCH | 22 |
   | T-LIVE full | 26 |
   | three T-LIVE quick variants | 40 |
   | T-WAKE-LAT | 3 |
   | `check_cores_structure.sh` | 19 |
   | `mutate_cores.sh` | 10 |
3. **The frozen suite against the ON machine** (`tests/host/run_suite_cores_on.sh`, a fresh `-DAMINDS_MACHINE_CORES=ON` tree, SPEC 6 (c)):
   - The stack arithmetic is printed first: 3 x 5,060,736 = 15,182,208 B, limit 65,536 KiB.
   - Negative control: `test_machine_timed_bus` and `test_timing_master_clock` both crashed with SIGSEGV under 8 MiB, as expected.
   - ctest under `ulimit -s 65536`: **233/233 passed**. `flip_identity` is DISABLED and was not run, as in the default tree. 12 min 20 s.
4. **The Oracle at epsilon = 0** (`tests/host/oracle_cores.sh`; output `docs/gate3/oracle_cores.out`, run at commit 7). On *State of the Art* (12,800 fields), *Capricorn One* (12,000) and *Workbench 1.3* (6,000):
   - The manifest, rows, audio and barrier outputs of the serial and cores runs are all SAME (12 of 12).
   - The F lines equal the golden manifests line by line, both runs: 12,800 (3,916 of them with `frame_lines` not 312 or 313), 12,000 and 6,000.
   - The barriers are identical, serial against cores: 3,993,600, 3,744,735 and 1,872,000.
   - `oracle frames` and `oracle audio` against the Frozen Reference: VERDICT PASS, 0 rows and 0 samples differing.
   - Two cores runs (`--cores-delay-seed` 1 and 2) are identical at every barrier.
   - `fqw` is 0 and `ww` equals the F-line count in all six cores runs.
   - The *Workbench 1.3* 120-field keyboard-reset script (R0522's T7b): the four outputs are SAME.

   **The result carries to the final commit.** The 16 objects of `aminds_machine_cores` and `refexport_core_cores` built from `ac2b824c` and from the final tree are byte-identical. Commits 8 and 9 changed `src/machine` only inside `#ifdef AM_CORES_CHECK`. `refexport_main.c.o` differs only in its embedded build-identity string.
5. **`rcm` against the 100 us threshold: a FINDING (D10.6's reading rule), not a FATAL.** The worker's largest per-replay CPU time:

   | run | rcm |
   |---|---|
   | the Oracle's six cores runs, two at a time | 5.16 ms and 12.62 ms (State of the Art); 4.42 ms and 9.71 ms (Capricorn One); 6.78 ms and 2.16 ms (Workbench 1.3) |
   | single *Capricorn One* run on a quiet host, seed 1 | 0.52 ms |
   | the same, no delays | 3.66 ms |
   | `docs/gate3/rcm_diag.c`, 1,500 fields | 0.133 ms and 0.121 ms (the worker's lock acquisition up to 92.6 us) |
   | `docs/gate3/rcm_diag.c`, 12,000 fields | 0.489 ms (the lock acquisition up to 243 us) |

   T-LIVE full printed 17 such findings under concurrent load. This VM's `/proc/stat` steal column is 0 on all four CPUs, which is consistent with hypervisor preemption being counted as the thread's CPU time. No run hit the host deadline (Delta_h 1 s, Delta_lock_h 100 ms). Every run's output is exact. Whether this host can show the A72's per-replay cost at all is for Gate 4 to read. The board figure is R0542's K-image reading (Amends row 16).
6. **The mutants** (`tests/host/mutate_cores.sh`, run in `verify` at `cfabb574`): **28/28 killed**. These are the 25 of D13, with 22 split into 22a (killed by T-LAYOUT) and 22b (a build failure), and 25 split into 25a, 25b and 25c. Mutant 7's two ordering variants also fail T-WAKE-LAT (ldar p90 1,375 ns, other-word p90 1,334 ns). Two kills are hangs to the limit (3 by T-QUEUE, 21 by T-STALL). The selftest (the identity mutant) passed for all 14 named tests.
7. **Structural checks:**
   - `check_cores_structure.sh` CS1-CS10: 10 rules, 0 failed; `--selftest` caught 9 of 9 planted defects.
   - `off_preprocessed_identity.sh` (CS7): the 14 units and 25 headers preprocess, without `AM_CORES`, to `09558f1d`'s text.
   - Frozen checks: `check_denise_process_structure.sh` 20/0, `check_component_observation.sh` 19/0, `check_smp_barrier.sh` 19/0, `check_smp_flip.sh` 10/0, `check_hash_coverage.sh` 7/0.
   - The R0526 runners SPEC 8.2 names: `mutate_denise_record.sh` ALL KILLED (42 + 8) with every control as required, and `mutate_denise_code.sh` 18/18.
   - `check_reference_frozen.sh` passes (`8aa205e5` plus 2 corrections); `tests/verify_repository.sh` ALL CHECKS PASSED.
   - `docs/sources/verify_quotes.sh` 117 and `verify_quotes_gate1.sh` 367: all quotations present.
8. **Other measured figures:**
   - T-LAYOUT: `sizeof(am_machine_t)` ON = 5,060,736, pinned under `AM_CORES` in `tests/machine/test_disk_drive.c:1405`, `:1417` (C-C).
   - T-QUEUE: 331 forced full-queue waits on run B, 11 wrap waits.
   - T-WAKE-LAT: real p50 84 ns, p90 333 ns, against the 550 ns threshold.
   - T-MARK: 468,000 rows per title, the mark equal to the timing at every append.

### Test-authoring defects found and fixed (recorded, not silently corrected)

- **Harness and test bugs:**
  - The row chain was seeded with FNV instead of 0.
  - T-QUEUE (a) first ran on the parked loop, where no full-queue wait can occur.
  - T-QUEUE's scripted worker replayed one record too many, through the closing clock read; `cores_spin` now clears `wait_active` before that read.
  - The lockstep grant clock banked grants and lost the CPU set after the first pin.
  - T-FA compared the late driver's audio, and asserted full-queue waits on run S.
  - T-MERGE's threshold was 1,000 and is now 900.
  - T-MARK assumed a mark in every field.
  - A 40M step cap truncated *Workbench 1.3* at about field 825. The cap is now 2e9, and reaching it fails the run.
  - T-SINKS' per-step line table did not scale.
  - A T-STALL flag was cleared before the join. That run hung, and was killed by its PID.
  - The injected clocks were sensitive to load and are now gated by a heartbeat.
  - The hold-to-target workers raced past the merge target.
  - TSAN flagged the harness watchdog's own read (`tests/host/tsan.supp`).
- **Mutant fixes:**
  - Mutant 19 survived, because the reset's Paula sync had no work between steps. It is now killed by T-RESET (a3): an elapse of 130 colour clocks, then the reset.
  - Mutant 20 was flaky under TSAN. It is now killed by a check-build assert that `den_fold` and the merge body hold the lock.
  - Mutant 21 did not build.
  - Mutant 22 was equivalent, and was split into 22a and 22b.
  - **Mutant 14 survived the final `verify` of commit 8 (27/28).** Its only killer was the worker's race-dependent assert. Commit 9 added a check-build assert at the hand-over (the record is closed and `pub` has not reached it), which kills it at the first close: 5 runs of 5. Mutant 13, also a race, was killed in 7 runs of 7.
- **The verify echo lines** broke `/bin/sh`, first on apostrophes and then on parentheses. As a result, `verify` at commits 2 and 4 stopped at R0541's first echo line, with 31,405 and 31,409 PASS and 0 FAIL. Commit 5's `verify` failed R0536 T10 and T11 because my own tests ran beside it and loaded the host. **Commits 2-8 are therefore not each proven `verify`-green as SPEC section 10 asks; the final commit is.**

### Deviations from the specification, with reasons

1. **Commit grouping.** T-MERGE, T-RESET, T-STALL and T-TEARDOWN landed in commit 5, not 4: they need D7's mark to pass. Each amended frozen check landed in the commit that would otherwise have broken it.
2. **Frozen checks amended beyond SPEC 8.2's list.** Each was amended where it lives, with an R0541 annotation:
   - `check_hash_coverage.sh` (directive lines, `_Alignas`).
   - `check_denise_process_structure.sh`: an OFF/ON view plus ON rows; ON (18) falls back to `find` outside a git work tree.
   - `check_component_observation.sh` (an OFF view; row (7c) requires exactly the 11 declared ON differences).
   - `check_smp_barrier.sh` B12 (R0541's files excluded; the observation check pinned by sha256).
   - `check_smp_flip.sh` F1, F3, F5 (the E-LPROF option removed), and R0539's declared patch for `smp_rpi4.c` re-cut.
   - The root frame guard (`-Wframe-larger-than`), scaled to three ON machines, 15,325,000, under the ON option only.
   - R0519's T6 (d) clock bound, scaled by the pool's ratio (20,000 x 256 / 2) under `AM_CORES` only; measured 133,002 clocks against the OFF build's 661.
   - R0532's T-WIN marker case, whose hand-built bus is given a Denise row with the mark under `AM_CORES` only.
   - R0526's `mutate_denise_code.sh`: JT11's and JT18's anchors.
3. **T-WAKE-LAT's threshold** is 550 ns, from a measurement on this host, not the 20 us estimate. The armed-after-compare variant is not separated by latency under a paced producer and is printed as INFO: its lost wakes need a store inside the compare-to-arm window, so R0542's assembly check pins the form.
4. **Five host libraries, not three.** `aminds_machine_cores_check_outline` (default outline atomics) and `aminds_machine_cores_tsan` were added for the T-LIVE variants and TSAN. CS10 checks all five.
5. **T-QUEUE is two executables** (`test_cores_queue` and `test_cores_queue_check`), because (d) links the check library.
6. **The drain-switch stall** is tested in T-SWITCH, where the switch library lives, not in T-STALL.
7. **The LIVE delay distribution** was tuned to long 1/16,384 and short 1/32. Both distributions are printed in every run (N-5).
8. **Check-build assertions added in `src/machine`** beyond SPEC 11.3's shape: `den_fold` and the merge body hold the lock (mutant 20), and the hand-over's publication (mutant 14). Both are inside `#ifdef AM_CORES_CHECK`.
9. **`mutate_cores.sh` prints 28 rows for the 25 mutants** (22a/22b, 25a/b/c). Its scratch copy is fresh on every run and is deleted on exit; `R0541_MUT_REUSE=1` keeps it for development.

### Not resolved here (for Gate 4 or later, none a stop)

- **The `rcm` FINDING** (item 5), reported as D10.6 requires. It is not a FATAL and not an R-Q3-RETURN: no deadline fired and logical liveness is proved by T-LIVE, T-STALL and the mutants.
- **Older runners not re-run against this tree:** R0539's `mutate_flip`, R0536's `mutate_smp_bar`, R0527's `mutate_paula_code.sh` and R0532's `mutate_window_code.sh`. They take board build directories, or were already stale before R0541 (`mutate_flip`, `mutate_smp_bar`). They are not in `verify`.
- **A pre-existing leak, recorded, not fixed (frozen, outside this release's scope).** `check_smp_barrier.sh:262` and `check_smp_release.sh:89` create `/tmp/r0539_unflip.*` files and never delete them, about 8 per `verify`. The 105 files and those of the last two runs that this session's own runs left behind were deleted, by modification time after the base commit. Older ones are not this session's and were left.
- **Bare-Metal Target Validation is not applicable to R0541** (Q1 S1: no board image, no sitting). R0542 carries sittings (b) and (c), which are Francesco's alone: the board worker, the options, the hash image's lift and the K image's tripwire and worst-replay reading.
- Gate 5 (freeze) is a separate, explicit step and is not declared here.
