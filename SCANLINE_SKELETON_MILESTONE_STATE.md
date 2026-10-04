# SCANLINE SKELETON MILESTONE — Persistent State

**Read this file first.** It is the resumption point for the active
milestone. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-10-01 at Gate 0**, the third milestone of Roadmap v2.0 §9B,
after the Perceptual Oracle milestone met its acceptance. **Both predecessors
were CLOSED by Francesco on 2026-10-02**; their open rows are carried below. Predecessors:
`PERCEPTUAL_ORACLE_MILESTONE_STATE.md` (the instrument this machine will be
judged by; it leaves ε and the event traces to this milestone),
`FROZEN_REFERENCE_MILESTONE_STATE.md` (the Reference at `8aa205e5`, tree
`reference/`, golden output in `golden/`).

## What to read, and in what order

1. `Aminds_Development_Manifest_v2.0.md` §17.2–17.3 (the scanline as
   execution quantum; the barrier contract: line-start state, the
   in-line schedule Copper → CPU → Denise one behind, what a component may
   observe, the blit's provisional start at the barrier, positioned
   writes and interrupts, the merge and its tie-break, the one cross-core
   wait, the budget's two dimensions), §18.3 (the per-line budget), §20.3
   (debt), §20.4, §17.6 (disclosed approximations), §17.8 (what the Oracle
   expects: `F field line bound` and `A field line` event traces).
2. `Aminds_Strategic_Roadmap_v2.0.md` §9B *Scanline Skeleton*: one core,
   deliberately; starts from a copy of the Reference's code; replaces the
   per-clock stepping with the line loop, the per-line budget and the
   barrier merge; **its Gate 0 sizes it honestly rather than calling it a
   removal**. Acceptance: *Workbench 1.3* boots and passes the Oracle; a
   repeated run is identical at every barrier.
3. The DTP research (R0485–R0494, R0499): who observes whom — the
   publication each component owes at the barrier — and the slack map
   the scanline came from (`docs/research/dtp/00_brief.md` and the
   releases' own `docs/`).
4. `docs/adr/` — the Reference's record stands and is **not** the new
   machine's: every per-slot decision (ADR-0015, 0016, 0036 among them) is
   Reference-only by R0502's classification; the new machine's
   architecture takes **new ADRs**, each with a blind Gate 2 and
   Francesco's ratification before implementation (§6.3).
5. `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`.

## The objective, from the Roadmap

The new execution model on one core: the line clock, the barrier and its
publication rules, the per-line DMA budget from display mode and DMA
state, the Copper's exact horizontal position, the 68000's estimated write
positions from its own budget. Single core: the model is proved, not the
parallelism.

## Standing constraints that bind every release here

- The Reference (`reference/`) is never edited. The new machine is
  developed in `src/machine` (Manifest §2.3.2) — which today still *is*
  the Reference's code byte for byte; the first release that changes it
  is the first line of the new machine, and `check_reference_frozen.sh`
  keeps the two apart.
- Architecture before implementation: the barrier/merge, the budget, the
  estimated position and debt, the blit start, Denise one behind, the
  event traces — each an ADR ratified before its code (§6.3).
- Every release ships with the Oracle's verdict on *Workbench 1.3* against
  `golden/workbench_13` (and on the other two titles, reported, not yet
  required), and with the determinism check (two runs, identical rows and
  audio at every field).
- ε (the CPU's relative line-time estimate error) is derived in this
  milestone, written down, and given to the Oracle before any verdict on
  this machine is a verdict.

## Gate 0 — sizing the rewrite

`releases/R0516_Skeleton_Gate0/R0516_Skeleton_Gate0.md`: the spine measured (73k lines kept, 5–8k rewritten, 2–3k new), the seven decisions named, 1–3 first.

## Release ledger

| release | scope | state |
|---|---|---|
| **R0516** | Gate 0 of the milestone: the Reference's spine sized (eight per-CCK engines, the grant loop, 619 bus-coupled CPU sites), the seven ADR-level decisions named, their order fixed (line loop and barrier; per-line budget; CPU line time, position and ε — then Copper, Blitter, interrupts, traces) | **FROZEN 2026-10-02 (Gate 5, document-only)** — Gate 0 of the milestone complete: the spine sized (restated under v2.1: the bus process kept whole, two detachments and a barrier), the seven decisions named, decisions 1–3 **RATIFIED** as ADR-0063/0064/0065 revision 11 with Manifest v2.1 and Roadmap v2.1 after ten blind Gate 2 reviews (`docs/gate2_blind_review_{1..10}.md`, `docs/adr_history.md`); decisions 4–7 are ADR-0066–0069, drafted by the implementing releases |
| **R0517** | Scanline Skeleton step 1: the line loop on step boundaries, the barrier and its hash, the determinism check, the exporter's input predicate — the machine's code unchanged, Denise and Paula still inline (ADR-0063 D1, D4, D5, D6; ADR-0064 D3, D5) | **FROZEN 2026-10-03** — ε = 0 on the three titles (F lines identical to golden; Oracle frames and progress PASS), two runs identical at every barrier (3.99 M / 3.74 M / 1.87 M), cost +2.3 % host time measured solo, verify 29,742/0; suite 15/0; residuals R-SK10–R-SK12 (`releases/R0517_Line_Loop/R0517_Line_Loop.md`) |
| **R0518** | Scanline Skeleton step 2: Denise detached onto the per-clock line record — composition one line behind, collisions as per-line deltas merged under E1 — with ADR-0066 (decision 4) and its blind Gate 2 | **Gate 0 done, ADR-0066 drafted 2026-10-03** (`docs/adr/0066-denise-process.md`: the per-clock line record, the private register image replayed one line behind, rows by stamp, the collision delta under E1 and the reset rule); blind Gate 2 attempts 1–3 FAIL (the phase within a clock; the machine reset's rewind and the first clock; the reset-only record and the folded delta — all applied), attempt 4 FAIL (one pending delta merged a line early — two accumulators), attempts 5–6 FAIL (the k-line wait; the hash after the reset filter), attempt 7 PASS WITH CONDITIONS, applied as revision 8 — **ADR-0066 RATIFIED by Francesco 2026-10-03** (amendments annotated in ADR-0063/0044/0037); **FROZEN 2026-10-03**: ε = 0 on the three titles (F lines identical, Oracle PASS, barriers identical across two runs), `test_denise_process` 35/0, `verify` PASS; cost solo **+17.0 %** against the Reference (R-DN6); `am_machine_t` 1,484,184 B; board image `r0518-bench` boot check 40/0 — `releases/R0518_Denise_Detached/R0518_Denise_Detached.md` |
| **R0519** | Scanline Skeleton step 3: Paula's output stage detached — the stage's inputs on the line record at every 64th clock, the sample delivered by the end of the step that executed its tap, the filter's state with it (ADR-0067, ratified 2026-10-03) | **FROZEN 2026-10-03**: ε = 0 on the three titles (F lines identical with audio, Oracle PASS, barriers identical across two runs), `test_paula_output` 55/0, R0518's suite 35/0, ctest 189/189, `verify` PASS; cost solo +18 % against the Reference (R-DN6); `am_machine_t` 1,485,952 B; R-DN7's two corrections in (§28.3, approved); board image `r0519-bench` boot check 40/0 — `releases/R0519_Paula_Output/R0519_Paula_Output.md` |
| **R0520** | Scanline Skeleton step 4: the boundary in every step (host schedule) and on the board, the HAL-side models' machine-facing steps at it, the host-facing halves handing events through a queue (ADR-0068, decision 6) | **FROZEN 2026-10-03**; **board sitting 1 the same evening: collisions OK, keyboard and joystick through the queue with no refusal** (`docs/gate4_board_sitting1.md`): ε = 0 on the three titles, two runs identical at every barrier, AMBAR1 byte-identical to R0519's on all three, `verify` 29,970/0, cost solo equal to R0519's (57.7 s both); Gate 0 done 2026-10-03; **ADR-0068 RATIFIED by Francesco 2026-10-03** ("Ratifico ADR-0068", revision 5, after blind Gate 2 attempts 1–3 FAIL and attempt 4 PASS WITH CONDITIONS; amendments annotated in ADR-0063/0066/0067/0044); **Gate 3 DONE** (escalated, `gate-new-mechanism-implementation`): `test_hal_boundary` 49/0, `test_input_port` 41/0, R0518/R0519 frozen suites unchanged (35/0, 15/0, 55/0), ctest 191/191, `verify` 29,961/0, `check_input_boundary.sh` 8/0 (22/22 mutants), board image `r0520-bench` 40/0; `am_machine_t` 1,485,960 B; the step merge mutation-checked by the orchestrator (6 failures with it disabled)** — `releases/R0520_HAL_Models_Barrier/R0520_HAL_Models_Barrier.md`: B1 the board has never run the barrier, so CLXDAT reads zero on every board image since R0518 and the closed-record FIFO overflows silently (run on the host; R-DN9); B2 R-DN8 confirmed; scope reconciled with Roadmap v2.1 without an edit (the barrier on the board is the Skeleton's; detaching the host-facing halves as processes and their §17.3 audit stay in *Independent Components*); 13 questions for ADR-0068 |
| **R0521** | Scanline Skeleton step 5: the complete barrier hash (ADR-0063 D2 (e), D5) and the exporter's record — ADR-0069, decision 7 | **FROZEN 2026-10-03**: ε = 0 on the three titles, two runs identical at every barrier under the complete hash, group 0 byte-identical to R0519/R0520 on all three, the Reference exporter reproducing the goldens byte for byte, cost +4.0 % against R0520; Gate 0 done 2026-10-03 — `releases/R0521_Exporter_Record/R0521_Exporter_Record.md` (research passes 1–2 in `docs/`): the hash's explicit field list and exclusions, the models and publications as driver-set data on `am_line_t` (revised at Gate 2), `trk[]` by its writes, the medium's identity, AMBAR2 with a group-0 continuity hash, the grammar (RESET, STATUS, DEV_STATUS, /KBRST, the eject defect), R-SK7/R-SK11/R-SK13/R-PA1; **R-0068-BOARD split off to R0522** (§28.3: board recording, transport, host replay); **ADR-0069 RATIFIED by Francesco 2026-10-03** ("ratifico ADR-0069", revision 7, after blind Gate 2 attempts 1–5 FAIL and attempt 6 PASS WITH CONDITIONS; amendments annotated in ADR-0061/0063/0066/0068); **Gate 3 DONE** (escalated): `test_complete_hash` 46/0, `test_exporter_record` 38/0, R0508's `test_refexport` 20/0, R0517–R0520 frozen suites unchanged, Oracle broken-build verdicts identical, ctest 194/194, `verify` 30,061/0, `check_hash_coverage.sh` 7/0 (38/38 mutants), board image `r0521-bench` 40/0; `am_machine_t` 1,485,976 B; group 0 on 400 fields of each title byte-identical to R0520's |
| **R0522** | Scanline Skeleton: the board's barrier hash against the host run (ADR-0063 D5's board clause, Manifest §17.8; R-0068-BOARD) — ADR-0070 | **Gate 0 done 2026-10-03** — `releases/R0522_Board_Hash/R0522_Board_Hash.md`: a per-field fold over the UART (§17.8), the board's input recorded as script lines at §17.8's grain and replayed by the new-machine exporter, a diagnostic image (`AMINDS_BOARD_HASH`), the port's record sink (amends ADR-0068 D3/D4); first comparison without disk swaps; **ADR-0070 RATIFIED by Francesco 2026-10-04** ("ratifico ADR-0070", revision 6, after blind Gate 2 attempts 1–4 FAIL and attempt 5 PASS WITH CONDITIONS; amendments annotated in ADR-0068/0069); **Gate 3 DONE 2026-10-04** (escalated): `test_board_hash` 34/0, `test_board_method` 30/0 (T3 runs A–D: PASS over 31 fields with a 13,259-event script and one /KBRST; a two-wrap step and case (a) stopped at `[BK]`; a port-bypassing input named FAIL at field 5), `check_board_hash` 12/0, T7(b) byte-identical, frozen suites and Oracle verdicts unchanged, ctest 196/196, `verify` PASS, both board images 40/0 and reproducible; orchestrator mutations 2/2 killed; the tool's dirty-build test hook marks every PASS NOT ADMISSIBLE — `docs/gate3_implementation_notes.md` |

## Register — the rows this milestone owns

| item | state | owner / trigger |
|---|---|---|
| **R-SK10** the barrier hash's field list (R0517's subset) | **CLOSED 2026-10-03** — by R0521's freeze (ADR-0069 D1–D5: the eight-group chain over D2's lists) | owner: R0521 (ADR-0069) completes it per ADR-0063 D2 (e), and also carries ADR-0063 D5's publications (the host-facing halves' popped events, ADR-0068 D4); trigger: a divergence the subset would miss is a defect of R0521's scope |
| **R-SK11** writes inside a multi-line step attributed to the first barrier | **CLOSED 2026-10-03** — by ADR-0069 D7 (the fold ratified; reopens on a divergence whose diagnosis needs per-line attribution, owner the milestone, successor *Independent Components*) | owner: **R0521** (ADR-0069, the exporter's record and the complete hash — re-homed from R0518 on 2026-10-03: Denise's record stamps Denise's inputs, not the memory streams); trigger: the hash's completion |
| **R-SK7** the field boundary differs between the drivers: the exporter keys on `on_frame` (suppressed for a row with no units at the wrap), the board on `timing.frame` changing; on the deferred schedule `on_frame` almost never fires; `reset_at_226` is written and never read; AMBAR's `(frame, vpos)` is the record's opening stamp, not the beam at the boundary (ADR-0063, ADR-0068 D7; it had no row here until R0521's Gate 0) | **field-boundary clause CLOSED 2026-10-03** by R0521 (ADR-0069 D6: `fields_closed` on ADR-0066 D3's predicate); the remainder is R-SK7-CORES | owner: **R0521**; trigger: R0521's freeze |
| **R-SK7-CORES** on the deferred schedule `on_frame` fires only from the row delivery while the beam is at (0,0), not from the wrap as ADR-0066 D3 says for cores; how a consumer receiving rows after the wrap closes its frame hash and rows file, with lines and samples in stamp order and the last line's samples drained at a run's end (ADR-0069 D6) | OPEN | owner: *Components on Cores*; trigger: its Gate 0 |
| **C-0069-FLD** in case (a) — a `RESET` instruction ending at a field's last clock — the board skips that field's presentation, pacing, input-port field steps, disk change and write-through, which run at the next field (a Platform Output convention, ADR-0069 D6, Decision 1(a)) | OPEN | owner: *Independent Components* (presentation's release); trigger: a title that executes case (a) |
| **R-0069-STAMP** ADR-0066 D3's exporter obligation for a title that executes a `RESET` instruction (the Reference's stamp for that row) is not implemented (`refexport.c`'s `on_line` uses the row's `vpos`) | OPEN | owner: the Scanline Skeleton milestone, successor *Independent Components*; trigger: a title that executes a `RESET` instruction |
| **R-0069-M2** the exporter's script insert loads into the inserted medium's buffer before ejecting: a second insert's eject decodes into the new bytes; a short read overwrites the inserted medium with no eject, insert or decode — both against ADR-0061 D6's exclusive-writer rule; pre-existing; left to its own release by ADR-0069 Decision 2 (§28.3) | OPEN | owner: the Scanline Skeleton milestone, successor *Independent Components*; trigger: a script with two inserts |
| **R-SK12** the write taps are process-wide statics | **CLOSED 2026-10-03 by R0518** | the taps stay process-wide (one machine per process on host and board), as decided; `main.c`'s `sizeof(am_machine_t)` assertion revised to 1,484,184 and the disk-block offsets to their measured values (R0518 Gate 3 notes) |
| **R-DN5** the new machine refuses NTSC (ADR-0066 D1); the live suites' NTSC bodies are fenced behind `AM_R0518_NTSC_ADMITTED` (0), each replaced by the refusal | OPEN | owner: the Roadmap revision that admits NTSC; trigger: that revision — it reopens ADR-0066's PAL-only clause (the record's 227-clock line) and flips the switch in `test_timing_master_clock`, `test_ports`, `test_disk_drive`, `test_disk_fifo`, `test_interlace_timing`, `test_denise_playfield` |
| **R-DN6** cost: R0518 measured +17.0 % host time against the Reference, solo (R0517: +2.3 %) — the record's appends and Denise's replay on the bus process's core | OPEN | owner: **Components on Cores** (Denise's replay leaves the bus core; R-DN4 sizes the queue); trigger: that milestone's Gate 4 measures the bus core alone, or a board sitting shows the 50 Hz image losing real time before then — **FIRED 2026-10-03** in R0472's sitting 1 (Bubble Bobble on `r0472-joystick`: every field late from t ≈ 50 s, lead −3.4 s at t = 185 s, `ratio` 95–99), **not yet attributed**: the same disk on `r0472-ref` (pre-R0518, `e9217bda`) is prepared for the next sitting; **seen again 2026-10-03 on Monkey Island, and in R0472 sitting 3 (Bubble Bobble played on the R0519 image: `ratio` 94–96, −9.2 s at t = 215 s, against sitting 1's −3.4 s at 185 s on R0518 with no input — workloads differ, unattributed)**; **R0520's board sitting** (same disk, played): `ratio` 93–95, −9.48 s at 215 s (R0519: −9.2 s), −16.9 s at 330 s on `r0472-joystick` rebuilt on R0519 (ratio 89–91 during the load, 1.26 s behind, top speed 102–103 %) |
| **R-DN7** — **CLOSED 2026-10-03 by R0519** (the persistent, bounded list in `am_machine_t`; tested in `test_paula_output` T6). R0518's reset-only digest list is local to `am_machine_line`, with two latent defects: a reset-closed record popped after a call's last barrier (a machine reset from `on_frame` during `am_machine_line`) is never hashed, and digests past 64 between two barriers are dropped silently (`if (n_reset < 64u)`, found by attempt 8) — both contrary to ADR-0066 D6 — latent (no exporter path; the board does not call `am_machine_line`); found by ADR-0067's blind Gate 2 attempt 3 | OPEN | owner: **R0519 Gate 3** — inclusion approved by Francesco under Manifest §28.3 on 2026-10-03 (ADR-0067 Decision (2)) (ADR-0067 D4 moves the list into `am_machine_t`, persistent across calls); trigger: R0519 Gate 3's entry |
| **R-DN8** ADR-0066 D1 says the board's /KBRST runs `am_machine_reset` inside `on_frame`, and R-DN4 "mid-step"; the code takes it in `ks_field`, the guest loop's per-field hook between steps (`src/hal/rpi4/main.c`, `guest.c`; the display sink's `on_frame` is empty) — the ratified premise is wrong, the results unaffected (found by ADR-0067's blind Gate 2 attempt 4) | **CLOSED 2026-10-03** by ADR-0068's ratification (the premise restated: /KBRST at a field-closing step boundary, inline note in ADR-0066 D1) | owner: **R0520** (ADR-0068, which moves /KBRST to the barrier); trigger: R0520's Gate 0 restates the premise from the code |
| **R-DN9** the board never runs `am_machine_line`, so Denise's collision merge never writes `CLXDAT` on board images since R0518 (`r0518-bench`, `r0519-bench`, `r0472-joystick`: the guest reads zero), and the closed-record FIFO fills after about 13 fields and drops records with `den_closed_overflow` set, which `am_machine_step` does not check — undisclosed by R0518; invisible to the Oracle (the acceptance set reads `CLXDAT` zero times); run on the host 2026-10-03 (`releases/R0520_HAL_Models_Barrier/tests/host/gate0_clxdat_step_only.c`: steps only `0000`, line loop `0267`; after ~5,000 lines `AM_OK` with the flag set) | **CLOSED 2026-10-03 by R0520's freeze** on the host (T1: a step-only driver and the line loop give the same CLXDAT; the merge mutation-checked); **confirmed on the board 2026-10-03** (`r0520-joystick`, Bubble Bobble: "Collisioni OK", `releases/R0520_HAL_Models_Barrier/docs/gate4_board_sitting1.md`) | owner: **R0520** (ADR-0068 D1: the boundary's machine-side duties in the step that closes a line, for every driver on the host schedule; D5 the board's boundary); trigger: R0520's freeze closes it; until then a title that uses hardware collisions misbehaves on board images from R0518 on, and `r0472-ref` (pre-R0518) does not |
| **R-SK13** R0517's release document (frozen) contradicts its own spec and code twice: scope item 2 says input events moved into the barrier (they stay in the exporter, `refexport.c:300-313`), scope item 3 says the hash includes the keyboard and pointing models (`line_barrier` hashes neither) — the spec and code govern (§11.1) | **CLOSED 2026-10-03** — by ADR-0069 (R0521's half by D1–D2, D5, D8; R0517's scope items 3–4 superseded by declaration) | owner: R0521 (the hash's field list, ADR-0069); trigger: each release's Gate 0 cites this row instead of R0517's scope items |
| **R-0068-BOARD** the board's barrier hash and its comparison with the host run, which needs the board's live events recorded with their boundaries and replayed on the host (ADR-0063 D5; ADR-0068 D7) | OPEN | owner: **R0522** (moved by ADR-0069's ratification, 2026-10-03; §28.3: board recording, transport, host replay, on R0521's complete hash); the board's models must be initialised at the same point as the host replay's (the pointing model's counters, the keyboard's absolute `now_us`); the ROM's identity is absent from the board comparison; Manifest §17.8's "per-field hash stream over the UART" to be reconciled at R0522's Gate 0; closes when Francesco's sitting compares equal over ≥ 3,000 fields before any `[BK]`, including keyboard, joystick and one /KBRST (ADR-0070 Register); trigger: R0522's sitting |
| **R-0070-SWAP** disk swaps in the board comparison (media provenance, the disk change against /KBRST, R-0069-M2) (ADR-0070 D1) | OPEN | owner: the Scanline Skeleton milestone, successor *Independent Components*; trigger: a title that needs a second disk, or R-0069-M2's release |
| **R-0070-MOUSE** the mouse not compared on the board (its event rate exceeds the UART as text) (ADR-0070 D7) | OPEN | owner: the milestone, successor *Independent Components*; trigger: the first board comparison of a mouse-driven title (Workbench 1.3), or a sitting that needs the mouse |
| **R-0070-LOC** localising a divergence inside a field (ADR-0070 D8) | OPEN | owner: the milestone, successor *Independent Components*; trigger: a sitting whose comparison names a field |
| **R-0070-KV** a key rewinding within a field (/KBRST on a multi-line step, case (a)) or a step crossing two field wraps stops the comparison at `[BK]` (ADR-0070 D4) | OPEN | owner: the milestone, successor *Independent Components*; trigger: a capture with `[BK]` before 3,000 fields |
| **R-0070-TX** the hash image's UART stalls and buffer waits, and the input refusals they can cause (ADR-0070 D4, Decision (f)) | OPEN | owner: the milestone, successor *Independent Components*; trigger: in a compared window, `in_refused`, `bh_waits` or `bh_drops` above 0, or `bh_max` ≥ 19,967 µs |
| **R-0068-GRAMMAR** keyboard RESET and STATUS events in the exporter's script grammar, so /KBRST gets an exporter-level determinism check (ADR-0068 D7) | **CLOSED 2026-10-03** — by R0521 (ADR-0069 D9: key reset, key status, pad status, /KBRST in both exporters) | owner: **R0521**; trigger: R0521's Gate 0 |
| **R-0068-EJECT** the exporter's script parser rejects `F:L disk eject` as malformed (only `F disk eject` parses); predates R0520, shared by both exporter builds (found by R0520 Gate 3, T8) | **CLOSED 2026-10-03** — by R0521 (ADR-0069 D9: the parser in line with R0508's grammar) | owner: **R0521** (the script grammar, with R-0068-GRAMMAR); trigger: R0521's Gate 0 |
| **E-0068-1** three editorial inconsistencies in ratified ADR-0068's text, the code following D1 each time: §Amends says the step "pops" closed records with no line attached (D1: none is retained); the list of `clx_merged`'s writers omits `am_line_attach` (D1 and the spec clear it there); the Scope line names `am_input_bridge.c`, which D4 leaves unchanged (found by R0520 Gate 3) | **CLOSED 2026-10-03** — approved by Francesco ("ADR-0068 approvata"), recorded as Erratum E1 at the head of ADR-0068's Context, the ratified text unchanged | owner: Francesco |
| **R-0068-FIFO** the closed-record FIFO's 4,095 entries with a line attached, against a step's line ends, which no bound in the record caps (ADR-0068 D1) | OPEN | owner: the Scanline Skeleton milestone; trigger: a title or harness that reaches it (`AM_ERROR_CAPACITY`) |
| **R-0068-TA** after an input-queue refusal, the recovery's BREAKs can be dropped by the keyboard model's full 10-deep type-ahead, leaving keys down until pressed again (ADR-0068 D4) | OPEN | owner: the Scanline Skeleton milestone; trigger: a sitting that reports a stuck key with a nonzero refusal count |
| **A-0068-AUDIT** the board's reads of live machine state outside the boundary (the LED after every step, the status line, the drain) and the disk-image I/O inline at the field boundary (ADR-0068 D5, D7) | OPEN | owner: *Independent Components*; trigger: its Gate 0 |
| **C-0068-RPO** the measurement images' one-time disk insert from the drain, a departure from ADR-0063 D1 (5) (ADR-0068 D7, Decision 1(c)) | OPEN | owner: *Independent Components*; trigger: its Gate 0, or the next release that changes those images |
| **C-0068-Q** the input queue's capacity (4,096 events) and its refusal-and-recovery rule (ADR-0068 D4, Decision 1(a)) | OPEN | owner: the Scanline Skeleton milestone; trigger: a sitting that reports a nonzero refusal count |
| **R-DN1** Denise's record capacity: 227 slot-bound register entries plus 29 of chosen headroom; an overflow is `AM_ERROR_CAPACITY`, never a dropped entry (ADR-0066) | OPEN | owner: the Scanline Skeleton milestone; trigger: a title or harness that reaches it |
| **R-DN4** the record queue's depth on cores — for both consumers, Denise and Paula's output, and with its compaction branch no longer applicable as written, every record carrying Paula's TAPs (ADR-0067 C-0067-CORES); ADR-0066; its sentence on R0517's `now_index − start_index` across a rewound `cck` is superseded by R0518's serial loop, and its /KBRST premise by R-DN8; its R0520 sentence is moot, ADR-0068 §Register) | OPEN | owner: **Components on Cores**; trigger: that milestone's Gate 0 |
| **R-PA1** Paula's samples carry their stamps inside the process only; a driver that does not step (`am_bus_elapse`, `am_bus_cpu_cycle`, `am_bus_settle`) receives them at line closes (ADR-0067); the owner also needs the clock of the boundary after the wrap, or a per-sample step index | OPEN | owner: *Independent Components* (re-homed at R0521's freeze, ADR-0069 §Register), successor *Components on Cores*; trigger (ADR-0067 `0067:533-535`): a consumer of samples by stamp — A-0067-AUDIT's closed-records outcome or C-0067-CORES's second option — checked first at *Independent Components*' Gate 0 |
| **C-0067-CORES** the cores schedule's open-record timing for Paula's output (a barrier read under a reading of Manifest v2.1 §17.3, or a read after the line closes with re-partition by stamp), the sink's attach/detach and the machine reset between barriers, the ring's depth, record-slot reuse gated on both consumers, ADR-0066 R-DN4's compaction branch (ADR-0067 D3) | OPEN | owner: **Components on Cores**; triggers: that milestone's Gate 0, and *Independent Components*' Gate 0 for slot reuse (the record's copy discipline) |
| **A-0067-AUDIT** an open question for *Independent Components*, whose audit is "a structural check, not a test" (Roadmap line 298): whether Paula's host reads of the open record (ADR-0067 D3 clause (b)) pass it, or Paula's host schedule must move to closed records with re-partition by stamp, which would also require amending ADR-0056 A3.1/A3.5  | OPEN | owner: **Independent Components**; trigger: its Paula release's Gate 0 |
| **E-0063-D1.2** ADR-0063 D1 (2) cites ADR-0056 as the audio DMA engine's delivery ADR; ADR-0056 is the Pi 4's PWM delivery (found by ADR-0067's blind Gate 2 attempt 5) | OPEN | owner: ADR-0067's ratification, whose §Amends declares the citation correction (fallback: the Scanline Skeleton milestone); trigger: that ratification |
| **R-PA3** the persistent reset-only digest list's 128 is a chosen bound (ADR-0067) | OPEN | owner: the Scanline Skeleton milestone; trigger: any harness or driver that reaches it |
| **R-PA5** a machine reset called from a sink callback (`on_frame`) while a step is settling its bus-cycle debt makes that step run 255 clocks longer: the nested reset zeroes the debt counter and the outer loop decrements it past zero — the Reference's code, untouched by R0519, and identical in the Reference (found at R0519 Gate 3) | OPEN | owner: the Scanline Skeleton milestone; trigger: any driver that resets the machine from a sink callback (today none: the board resets between steps) |
| **R0516-DEC — CPU and Blitter: one process or two** | **A chosen by Francesco 2026-10-02** (one process); Erratum E2 proposed, ADR revision 6 drafted | **CLOSED 2026-10-02** at the ratification of Manifest v2.1 |
| **R0516-DEC2 — the bus process or the pair alone** | **A2 chosen 2026-10-02, restatement confirmed; v2.1 drafted and passed its tenth blind Gate 2 with conditions**; two narrowings of the confirmed reading reported (the drive inside the bus process; the HAL-side models' machine-facing steps at the barrier) | **A2 chosen 2026-10-02, restatement confirmed, v2.1 drafted** | **CLOSED 2026-10-02** at the ratification of Manifest v2.1 |
| **E-17.3** — Manifest §17.3's self-inconsistency on Denise's lagged publications and `CLXDAT` (B7) | **CLOSED 2026-10-02 — Erratum E1 ratified, reading (i)**: barrier N+1 takes Denise(N)'s publications first; a state-changing read clears only the bits it returned | applied in the Manifest in place |
| **ε** — the compared machine's stated relative error of its per-line time estimate (Oracle, R0515) | to derive | owner: this milestone; trigger: the CPU budget ADR |
| **O-AUDIO-DMA** (from the Oracle milestone) | open | owner: this milestone; trigger: the new machine's trace exposes channel streams |
| *carried from the Reference (closed 2026-10-02)*: **R0510** present at vblank / 50 Hz | **R0510-A DONE 2026-10-02** (50 Hz: the beat gone); **R0510-B NEGATIVE the same evening and WITHDRAWN as default** — the sitting showed the top band worse, tearing inside the picture and the picture 0.77 s behind the music; the counters name two structural causes (a machine step can last 14 ms, so an in-loop poll misses the vsync by up to a field; the firmware's vsync tag returns ≥ 1.5 ms after the sync) — `r0510c-bench` (`AMINDS_VSYNC_ALIGN` OFF, 874,188 B, boot check 40/0) restores R0510-A for every sitting; **PARKED at Gate 0**: an asynchronous flip needs a timer interrupt (GIC source ruling, or the legacy routing to verify in the datasheet) or the cores — Francesco's choice (`releases/R0510_Present_At_Vblank/R0510_Present_At_Vblank.md`) | **Francesco's decision 2026-10-02: wait for presentation on another core (*Components on Cores*)** — R0510-B PARKED until that milestone; `r0510c-bench` is the sitting image; R0510-A's stationary band stands disclosed |
| *carried*: **R0472** joystick Gate 4 | **FROZEN 2026-10-03** (board acceptance met in sitting 3, J1–J7; `test_pad_quirk` in CMake and `verify`, 29,970/0) — **sitting 1 on 2026-10-03: the pad never mounted on the Pico** (`kbd_packets` flat for 130 s on a clean link; any HID mount, even a refused one, sends a packet), firmware ruled out (`releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting1.md`) — **C-PAD1 extended to the X/Y axes on Francesco's word 2026-10-03** (his Competition Pro drives X/Y, its hat never moves), threshold convention C-PAD2, firmware rebuilt, host 90/0 — **sitting 2 (same day, afternoon): still never mounted** with the X/Y firmware (`c27afdec`, cold plug; zero packets in 100 s), while keyboard and mouse work with the same image: the stop is inside TinyUSB's enumeration, before `tuh_hid_mount_cb` (`docs/gate4_sitting2.md`); a diagnostic firmware (`AMINDS_TUSB_LOG`, TinyUSB log on UART1 GP4) is ready for a short Pico-only sitting — **diagnostic sitting 1 (evening): enumeration and SET_IDLE succeed; the joystick drops off the bus after the report-descriptor SETUP and TinyUSB panics (`Invalid speed`, hcd_rp2040.c's unhandled no-device case)** — power (H1) or a mode-switch re-enumeration (H2); a self-powered USB hub separates them (`docs/gate4_diag1.md`) — **C-PAD3 (Francesco's request, no hub): a TinyUSB application driver for 0079:181c alone skips the report-descriptor request; diagnostic sitting 2: the joystick stays on the bus and sends reports (H2 confirmed)** (`docs/gate4_diag2.md`); part B (the game) next — **sitting 3 (evening): the joystick plays** (Francesco: "working very well"; `kbd_packets` 0→518 with zero link errors; J1–J7 yes (J6/J7 reported OK by Francesco the same evening); `docs/gate4_sitting3.md`) — the board acceptance is met; freeze after C-PAD3's test joins CMake/verify | owner: Francesco — the second sitting (new firmware, cold plug), `NEXT_BENCH_SITTING.md` §0; or abandonment |
| *carried*: **R-PT8**, **R-WB1** | board findings | owner: Francesco — sittings |
| *carried*: **`docs/adr/REFERENCE_SCOPE.md`** | **RATIFIED 2026-10-02** as guidance | closed |
| *carried*: **R-BL-IDLE** and the Reference's residual register | held | read in `FROZEN_REFERENCE_MILESTONE_STATE.md` and `PLATFORM_INPUT_MILESTONE_STATE.md` |

## Closure audit (prepared 2026-10-04, for Francesco's closure decision)

The Roadmap's acceptance for the Skeleton (§9B: Workbench 1.3 passes the Oracle
exactly at ε = 0; a run repeated is identical at every barrier) was met on the
host by R0521 (2026-10-03, under the complete hash). ADR-0063 D5's board clause
(the board hashed against the host run) is R0522's, whose sitting closes
R-0068-BOARD. This audit proposes, row by row, what happens to every open row
the milestone owns when it closes; **nothing below is applied until Francesco
closes the milestone**.

**A — resolved, to close at the milestone's closure**

| row | why |
|---|---|
| **ε** (to derive) | ADR-0065 sets it: "the error model §17.8 asks for has no terms: ε = 0 for every title and every stage" (`0065:57-59`); every release R0517–R0521 accepted at ε = 0 |
| **E-0063-D1.2** (ADR-0063 D1 (2)'s citation of ADR-0056) | ADR-0067's ratification annotated the correction inline in ADR-0063 D1 (2) ("citation correction", `0063:36`), which was this row's trigger |

**B — already owned by a later milestone or by the Roadmap; no action**

R-SK7-CORES, R-DN4, C-0067-CORES (*Components on Cores*); C-0069-FLD,
A-0068-AUDIT, C-0068-RPO, A-0067-AUDIT, R-PA1 (*Independent Components*,
R-PA1 with *Components on Cores* as successor); R-DN6 (*Components on Cores*,
fired, still unattributed: the `r0472-ref` comparison sitting attributes it);
R-DN5 (the Roadmap revision that admits NTSC).

**C — owned by the milestone, successor already named: move to *Independent Components***

R-0069-STAMP, R-0069-M2, R-0070-SWAP, R-0070-MOUSE, R-0070-LOC, R-0070-KV,
R-0070-TX.

**D — owned by the milestone, no successor named: proposed *Independent Components***

| row | reason for the proposal |
|---|---|
| R-DN1 (Denise's record capacity), R-PA3 (the reset-only digest list's 128), R-0068-FIFO (the closed-record FIFO with a line attached) | chosen capacities of the line record; *Independent Components* hardens the record for crossing a core and audits each component's inputs, which is where a capacity is re-derived |
| R-0068-TA, C-0068-Q (the input queue's type-ahead limit and capacity) | the HAL-side models' host-facing halves are *Independent Components*' first item (Roadmap v2.1 §9B) |
| R-PA5 (a reset from a sink callback during a step's settle) | a driver contract of Paula's output, whose audit is *Independent Components*' |
| O-AUDIO-DMA (the four channels' DMA streams compared, not only the mixed output) | not resolved: its trigger needs the new machine to expose the channel streams; the mixed output is compared exactly at ε = 0 in every release; *Independent Components*' Paula release is where the streams can be exposed |

**E — closed by R0522**: R-0068-BOARD, when the sitting compares equal under
its criterion.

**F — carried, Francesco's**: R0510 (presentation at vblank, parked until
*Components on Cores*), R-PT8 and R-WB1 (board findings, his sittings), R-BL-IDLE
and the Reference's residual register (held in their own files). They are not
the Skeleton's to close and pass as carried to the next active state file.
