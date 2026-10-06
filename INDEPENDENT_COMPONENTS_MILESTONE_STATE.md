# INDEPENDENT COMPONENTS MILESTONE — Persistent State

**Read this file first.** It is the resumption point for the active
milestone. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-10-04 at Gate 0**, the fourth milestone of Roadmap v2.1 §9B,
when Francesco closed the Scanline Skeleton ("Chiudo Scanline Skeleton") after
R0522's board sitting (`PASS over 17702 fields`, R-0068-BOARD closed).
Predecessor: `SCANLINE_SKELETON_MILESTONE_STATE.md` (closed history; its
closure audit re-homed the rows below). The Frozen Reference
(`reference/`, `8aa205e5`) and the Perceptual Oracle are closed; the
Reference's residual register is held in `FROZEN_REFERENCE_MILESTONE_STATE.md`
and `PLATFORM_INPUT_MILESTONE_STATE.md`.

## What to read, and in what order

1. `Aminds_Development_Manifest_v2.1.md` §17.2–17.3 — above all §17.3's rule
   (a)–(d) on what a component may observe, which is this milestone's
   acceptance check — §17.8 (the Oracle, ε = 0), §4.4 (scanline
   determinism), §13.5.
2. `Aminds_Strategic_Roadmap_v2.1.md` §9B *Independent Components*: one
   release per component, each made independent of the bus process between
   barriers, on one core — the HAL-side models' host-facing halves (keyboard,
   pointing, the serial line's far end, disk-image I/O; their machine-facing
   steps stay at the barrier), presentation, then for Denise and Paula's
   output the audit that each reads nothing but its record and the copy
   discipline that lets the record cross a core. **The order is by risk to
   the Oracle, lowest first, decided at this milestone's own Gate 0.**
3. The new machine's ADRs: ADR-0063 (the scanline machine), ADR-0064,
   ADR-0065 (ε = 0), ADR-0066 (Denise one behind), ADR-0067 (Paula's output),
   ADR-0068 (the HAL models at the barrier), ADR-0069 (the complete hash and
   the exporter's record), ADR-0070 (the board's hash against the host run).
   `docs/adr/REFERENCE_SCOPE.md` for which older ADRs bind the Reference only.
4. `SCANLINE_SKELETON_MILESTONE_STATE.md` — the ledger R0516–R0522 and the
   test-running practice of its last releases (R0521's `acceptance.sh`, the
   `verify` target, the board images and `tools/board_compare.sh`).
5. `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, `docs/guides/GATE0_RESEARCH_PROTOCOL.md`.

## The objective, from the Roadmap

Detach what remains of the machine's surroundings from the bus process —
the HAL-side models' host-facing halves and presentation — and harden
Denise and Paula's output as worker candidates, one release per component,
on one core. Acceptance, per release: the acceptance set passes the Oracle
(ε = 0); the component observes nothing outside Manifest §17.3's rule
(a)–(d) — a structural check, not a test.

## Standing constraints that bind every release here

- The Reference (`reference/`) is never edited (`check_reference_frozen.sh`).
- Architecture before implementation: every component's detachment that
  changes what it observes or when is an ADR, with a blind Gate 2 and
  Francesco's ratification before code (§6.3).
- Every release ships with the Oracle's verdict on the three titles at
  ε = 0, the determinism check (two runs identical at every barrier under the
  complete hash), and — where it changes a board image — the board build at
  40/0; a release that changes what the board computes owes a board
  comparison (`tools/board_compare.sh`, ADR-0070) at its sitting.
- Real-time on the board is Historical Fidelity: each component release
  measures its cost (R-DN6 is open: the board does not hold 100 % in play).

## Gate 0 — the order by risk

**DONE 2026-10-04 — R0523** (`releases/R0523_Independent_Components_Gate0/`):
order by risk to the Oracle, lowest first — **R0524** keyboard and pointing
host-facing halves (+ `tests/check_component_observation.sh`, the audit's
instrument) → **R0525** disk-image I/O → **R0526** Denise's record lifecycle and
copy discipline → **R0527** Paula's output → **R0528** presentation. The serial
far end does not exist in the tree (Q1). The Oracle is blind to input and disk
swaps (no events in the acceptance set): R0524/R0525 rely on the exporter
harness and the board comparison. **Q1 decided by Francesco 2026-10-06** ("Q1 si"): the serial line's far end does not exist in the tree, so the milestone reads it as vacuous — no release; the release that builds a far end defines its interface (ADR-0068 D7: it joins the port as a queue kind); **Q2 decided 2026-10-06**: Paula's open-record read passes by ADR-0067 D3(b)'s argument on one core, closed records moved to *Components on Cores*.

## Release ledger

| release | scope | state |
|---|---|---|
| **R0523** | Independent Components Gate 0: inventory, the §17.3 (a)–(d) audit (F1–F17), the order by risk, register mapping | **DONE 2026-10-04** (research release, no code) — Q1, Q2 with Francesco |
| **R0524** | the HAL models' keyboard and pointing host-facing halves; the observation audit script — ADR-0068 Amendment A1 | **FROZEN 2026-10-04**: one hand-off `port_take`, every port member owner-tagged, no word with two writers; **A1 RATIFIED by Francesco 2026-10-04** ("Ratifico Aq e Adr-0068", revision 2, after blind Gate 2 attempt 1 PASS WITH CONDITIONS); `test_input_halves` 26/0 (0 divergent seeds of 400), `check_component_observation.sh` (R1–R8, 9 rows) 59/59 mutants, amended assertions 17/17, the five suites unedited; Oracle at ε = 0 on the three titles and two runs identical at every barrier on `833de0eb`; `verify` 30,359/0; images `r0524-hash` (`e3ee0b4fc0f38f58…`) and `r0524-bench` (`68a9ebf33634f60e…`) 40/0, comparison exporter kept in `build-r0524-cmp/`; cost +0.15 ns per boundary on the host; **board comparison carried to R0525's sitting (R-0524-BOARD)** — `releases/R0524_Input_Host_Halves/` |
| **R0525** | disk-image I/O: a host half writing the card from a mirror published at the field boundary, one writer per word; R-0069-M2 fixed in both exporters — ADR-0068 Amendment A2 | **A2 RATIFIED by Francesco 2026-10-04** ("ratifico A2"; D1 second buffer deferred to *Components on Cores*, D2 swap stop accepted for now, D3 the lending reading of §15.6, D4 R-0069-M2 folded) after blind Gate 2 attempt 1 PASS WITH CONDITIONS and a pre-ratification prototype at 0/400; **Gate 3 DONE**: T-DIFF 0 divergences from HEAD over 400 seeds; **Gate 4 host DONE** on `1a040dfa` (Oracle ε = 0, two runs identical, `verify` 0 `[FAIL]`, images 40/0); Francesco's sitting 2026-10-04: Part A `PASS over 12339 fields` (R-0524-BOARD closed); Part B exposed the zero-Amiga-time swap (an in-flight write crossed onto the next diskette; R-IC-SWAPTIME), the write-through faithful; **FROZEN 2026-10-04** with R-IC-SWAPTIME and R-IC-DISKPC open — `releases/R0525_Disk_Image_IO/docs/gate4_board_sitting.md` |
| **R0529** | the disk swap in Amiga time: the drive left empty for N fields between eject and insert (R-IC-SWAPTIME), carrying R-IC-DISKPC — ADR-0071 | **ADR-0071 RATIFIED by Francesco 2026-10-04** ("ratifico ADR-0071, 1 sì, 2 sì, 3 sì, 4 sì": A alone, N = 100 fields, a gesture in the interval refused, the sitting's last immediate swap on copies) after blind Gate 2 (Opus, rule-14 deviation recorded) PASS WITH CONDITIONS; **Erratum E1 approved 2026-10-05** ("Approvo": the fifth intended difference, the load's re-anchor); **Gate 3 DONE**: T-ROM with Kickstart 1.3 — the crossing reproduced before, 0/0 after in 55 scenarios; T-DIFF-Z against R0525 with only the five intended differences; **Gate 4 host DONE** on `b0e17550` (Oracle ε = 0, `verify` 0 `[FAIL]`, images 40/0); Francesco's sitting 2026-10-05: swaps with 100 empty fields, no crossing, A and B across the power cycle — **FROZEN 2026-10-05** (R-IC-SWAPTIME, R-IC-DISKPC closed); the reboot after the writes hung, reproduced on the host on both machines → R-WB1 — `releases/R0529_Disk_Swap_Amiga_Time/docs/gate4_board_sitting.md` |
| **R0530** | Workbench hang after write-then-reboot (R-WB1): the CIA /IRQ → PORTS/EXTER latch follows the level — ADR-0023 Amendment A1 | **A1 RATIFIED by Francesco 2026-10-06** ("ratifico A1 ad ADR-0023, 1–6 sì") after blind Gate 2 (Opus) PASS WITH CONDITIONS; **Gate 3**: both machines, the Reference by base-plus-patch (`reference/corrections/R0530_level_latch.patch`), the R-WB1 diskette boots, goldens byte for byte; **Gate 4** on `3ebcf283`: Oracle ε = 0, `verify` 30,848/0, images 40/0; **FROZEN 2026-10-06**; tag **`frozen-reference-r0530`** (old tag kept); board repeat at the next sitting (R-WB1-BOARD) — `releases/R0530_Workbench_Hang/` |
| **R0527** | Paula's output: the component audit and the back-edges recorded — ADR-0067 Amendment A1 | **A1 RATIFIED by Francesco 2026-10-06** ("ratifico A1 ad ADR-0067, A sì") after blind Gate 2 attempt 1 FAIL (B1) and attempt 2 PASS WITH CONDITIONS; **Gate 3**: R15 (a)–(h), 35/35 mutants, six tests; no `src/` change; **Gate 4** on `b2cebdb6`: Oracle ε = 0, `verify` 30,881/0; no image, no sitting; **FROZEN 2026-10-06** — A-0067-AUDIT and A-0067-BACKEDGE (Paula) closed; R-PA1, C-0067-CORES to *Components on Cores*; R-PA3, O-AUDIO-DMA open — `releases/R0527_Paula_Output/` |
| **R0528** | presentation: the sinks leave the bus's clock; rows and samples consumed at the boundary from a published hand-off; field parity with the rows; the LED and status line classified; R-PA5, C-0069-FLD, R-0069-STAMP; A-0068-AUDIT's last part (R0523 rank 5, highest risk) | **Gate 0 DONE 2026-10-06** (`releases/R0528_Presentation/`): a caller-owned presentation log filled at the existing delivery points and drained at the step boundary — prototype byte-identical to HEAD on three titles (manifests, rows, raw audio, barriers; the board's picture flip by flip); R-0069-STAMP by a RESET flag on the row; R-PA5 closes by contract; new **ADR-0072** owed (Gate 2 on Opus); host cost 0–0.9 %; a ~20-minute sitting owed, batched with R0530's repeat; Q5 decided (no digest), Q1–Q4, Q6 with the ADR; **Gate 1 DONE** (ADR-0072 release-local); **Gate 2 (Opus)**: attempt 1 FAIL (the picture claim rested on a harness not running the specified wiring — D8's real form changes 1,029 of 12,800 SotA flips; Form H reproduces HEAD's picture), attempt 2 FAIL (an overstated ratification), attempt 3 PASS WITH CONDITIONS, applied as revision 4 — **awaiting Francesco's ratification with Q1–Q4, Q6, Q7 and the §14.2 reading** |
| **R0526** | Denise: the record's lifecycle and copy discipline — ADR-0066 Amendment A1 | **A1 RATIFIED by Francesco 2026-10-05** ("ratifico A1 ad ADR-0066, Q3 sì, Q4 sì, a b c d sì") after blind Gate 2 attempt 1 FAIL (citations) and attempt 2 PASS WITH CONDITIONS; **Gate 3**: rows and the full barrier hash `cmp`-equal to HEAD on the three titles, T-LEND/T-POISON/T-SLOT pass; **Gate 4** on `f9d3472a`: Oracle ε = 0, `verify` 0 `[FAIL]`, images 40/0, host cost −0.04 %; no board comparison owed; **FROZEN 2026-10-05** — A-0067-BACKEDGE Denise's part and R-IC-OBS-X (b) closed for the consumers; R-DN1, R-0068-FIFO restated open — `releases/R0526_Denise_Record/` |

## Register — the rows this milestone owns

Carried from the Scanline Skeleton at its closure (2026-10-04), text as it
stood there.

| item | state | owner / trigger |
|---|---|---|
| **C-0069-FLD** in case (a) — a `RESET` instruction ending at a field's last clock — the board skips that field's presentation, pacing, input-port field steps, disk change and write-through, which run at the next field (a Platform Output convention, ADR-0069 D6, Decision 1(a)) | OPEN | owner: *Independent Components* (presentation's release); trigger: a title that executes case (a) |
| **A-0068-AUDIT** the board's reads of live machine state outside the boundary (the LED after every step, the status line, the drain) and the disk-image I/O inline at the field boundary (ADR-0068 D5, D7) | OPEN | owner: *Independent Components*; the input part PASSES (R0524, ADR-0068 A1); trigger (restated 2026-10-04, the milestone's Gate 0 consumed): **R0525's Gate 0** (disk-image I/O inline at the field boundary) and **R0528's Gate 0** (the LED, the status line, the drain) |
| **C-0068-RPO** the measurement images' one-time disk insert from the drain, a departure from ADR-0063 D1 (5) (ADR-0068 D7, Decision 1(c)) | OPEN | owner: *Independent Components*; trigger: its Gate 0, or the next release that changes those images |
| **A-0067-AUDIT** an open question for *Independent Components*, whose audit is "a structural check, not a test" (Roadmap line 298): whether Paula's host reads of the open record (ADR-0067 D3 clause (b)) pass it, or Paula's host schedule must move to closed records with re-partition by stamp, which would also require amending ADR-0056 A3.1/A3.5  | **DECIDED by Francesco 2026-10-06** ("Sì spostiamo in Components in Core", answering R0523's Q2): ADR-0067 D3 (b)'s equivalence argument passes the milestone's structural audit for Paula's open-record reads on one core; the closed-records schedule moves to *Components on Cores* (with C-0067-CORES) — R0527 audits and records it, no schedule change | owner: **Independent Components**; trigger: its Paula release's Gate 0 |
| **R-PA1** Paula's samples carry their stamps inside the process only; a driver that does not step (`am_bus_elapse`, `am_bus_cpu_cycle`, `am_bus_settle`) receives them at line closes (ADR-0067); the owner also needs the clock of the boundary after the wrap, or a per-sample step index | OPEN | owner: *Independent Components* (re-homed at R0521's freeze, ADR-0069 §Register), successor *Components on Cores*; trigger (ADR-0067 `0067:533-535`): a consumer of samples by stamp — A-0067-AUDIT's closed-records outcome or C-0067-CORES's second option — checked first at *Independent Components*' Gate 0 |
| **R-0069-STAMP** ADR-0066 D3's exporter obligation for a title that executes a `RESET` instruction (the Reference's stamp for that row) is not implemented (`refexport.c`'s `on_line` uses the row's `vpos`) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a title that executes a `RESET` instruction |
| **R-0069-M2** the exporter's script insert loads into the inserted medium's buffer before ejecting: a second insert's eject decodes into the new bytes; a short read overwrites the inserted medium with no eject, insert or decode — both against ADR-0061 D6's exclusive-writer rule; pre-existing; left to its own release by ADR-0069 Decision 2 (§28.3) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a script with two inserts |
| **R-0070-SWAP** disk swaps in the board comparison (media provenance, the disk change against /KBRST, R-0069-M2) (ADR-0070 D1) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a title that needs a second disk, or R-0069-M2's release |
| **R-0070-MOUSE** the mouse not compared on the board (its event rate exceeds the UART as text) (ADR-0070 D7) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: the first board comparison of a mouse-driven title (Workbench 1.3), or a sitting that needs the mouse |
| **R-0070-LOC** localising a divergence inside a field (ADR-0070 D8) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a sitting whose comparison names a field |
| **R-0070-KV** a key rewinding within a field (/KBRST on a multi-line step, case (a)) or a step crossing two field wraps stops the comparison at `[BK]` (ADR-0070 D4) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a capture with `[BK]` before 3,000 fields |
| **R-0070-TX** the hash image's UART stalls and buffer waits, and the input refusals they can cause (ADR-0070 D4, Decision (f)) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: in a compared window, `in_refused`, `bh_waits` or `bh_drops` above 0, or `bh_max` ≥ 19,967 µs |
| **R-DN1** Denise's record capacity: 227 slot-bound register entries plus 29 of chosen headroom; an overflow is `AM_ERROR_CAPACITY`, never a dropped entry (ADR-0066) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a title or harness that reaches it |
| **R-PA3** the persistent reset-only digest list's 128 is a chosen bound (ADR-0067) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: any harness or driver that reaches it |
| **R-0068-FIFO** the closed-record FIFO's 4,095 entries with a line attached, against a step's line ends, which no bound in the record caps (ADR-0068 D1) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a title or harness that reaches it (`AM_ERROR_CAPACITY`) |
| **R-0068-TA** after an input-queue refusal, the recovery's BREAKs can be dropped by the keyboard model's full 10-deep type-ahead, leaving keys down until pressed again (ADR-0068 D4) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a sitting that reports a stuck key with a nonzero refusal count |
| **C-0068-Q** the input queue's capacity (4,096 events) and its refusal-and-recovery rule (ADR-0068 D4, Decision 1(a)) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a sitting that reports a nonzero refusal count |
| **R-PA5** a machine reset called from a sink callback (`on_frame`) while a step is settling its bus-cycle debt makes that step run 255 clocks longer: the nested reset zeroes the debt counter and the outer loop decrements it past zero — the Reference's code, untouched by R0519, and identical in the Reference (found at R0519 Gate 3) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: any driver that resets the machine from a sink callback (today none: the board resets between steps) |
| **O-AUDIO-DMA** (from the Oracle milestone) | open | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: the new machine's trace exposes channel streams |

**Rows added by R0523's Gate 0** (2026-10-04):

| item | state | owner / trigger |
|---|---|---|
| **A-0067-BACKEDGE** the bus reads Paula's `ring_overflow`, `cursor.serial`, `samples_produced` and Denise's `row->valid` (R0523 F5); ADR-0067's "publishes nothing back" does not describe them | OPEN | owner: R0526 (Denise's), R0527 (Paula's); trigger: each release's Gate 0 |
| **R-IC-OBS** no structural check forbids a read of another process's fields (R0523 F16) | **CLOSED 2026-10-04** by R0524 (`tests/check_component_observation.sh`, L1 within its stated limits; what it does not enforce is R-IC-OBS-X) | was owner: R0524 |
| **R-IC-ORACLE** the Oracle has no input or disk event and the barrier hash omits Denise's and Paula's outputs (R0523 F15) | OPEN | owner: the milestone; trigger: R0524's and R0525's Gate 4, R0526/R0527's Gate 0 |
| **R-IC-QUIET** `ks_quiet` is bound but `am_storage_status` has no caller | OPEN | owner: R0525; trigger: its Gate 3 |
| **E-IC-CITE** two ratified citations drifted: `refexport.c:215-216` → `257-258`; `main.c:2467-2530` → `2537-2621` (R0523 F17); the ADRs stay as ratified | OPEN | owner: the milestone; trigger: the next edit of the rows that cite them |
| **R-IC-SERIAL** the serial line's far end (Roadmap §9B lists it among the HAL-side models) does not exist in the tree; read as vacuous for this milestone by Francesco's decision (2026-10-06, "Q1 si") | OPEN (no release in this milestone) | owner: the release that builds a serial far end; trigger: a Roadmap item or a title that needs the serial port — it then joins the input port as a queue kind (ADR-0068 D7) |
| **R-IC-SWAPTIME** the disk-swap gesture exchanges the diskette in zero Amiga time: a guest write in flight at the eject continues onto the incoming diskette (R0525 sitting, Part B: blocks 1195–1196 of `MonkIsla.adf` became `wbtest.adf`'s and were persisted); present since R0479's gesture | **CLOSED 2026-10-05** by R0529 (board: 100 empty fields per swap, `swapb.adf` unchanged) | owner: a new release of this milestone (§28.3; the swap as an Amiga-time event — a new ADR, it changes what the guest observes); trigger: opened 2026-10-04 |
| **R-IC-DISKPC** R0525's write-through has not been seen across a power cycle on the board (Part B's step 7 not reached); R0482's sittings saw the same semantics persist | **CLOSED 2026-10-05** by R0529's sitting (A and B on the card after a power cycle) | owner: R-IC-SWAPTIME's release, its sitting (the disk part redone); trigger: that sitting |
| **R-IC-OBS-X** (ADR-0068 A1) | OPEN | what the check does not enforce: (a) state reached through a call into another unit (an accessor or function returning or reading global state: R1 matches identifiers by prefix, R6 objects by name); (b) the consumer writing into the record (R0523 F3, Denise); (c) the bus reading its consumers' state back (F5; A-0067-BACKEDGE); (d) L2; (e) R3 accepts a file-scope `static const T *p` as `const`; (f) R4d does not see a libc call on the whole port (`memset(port, …)`); (g) the exporter's script loader, inline in `rx_run`; (h) the board's reads at the LED, the drain and the status line other than `refused` (A-0068-AUDIT). Owner: *Independent Components*. Trigger: each later release's Gate 0 (R0525 to R0528) re-reads the list for its own component and either adds the rule or restates the item; the milestone's closure restates what remains. (b) is R0526's and (c) R0526's (Denise's) and R0527's (Paula's), by R0523's findings table (F3, F5). |
| **R-0524-BOARD** (ADR-0068 A1) | **CLOSED 2026-10-04** by R0525's sitting, Part A: `PASS over 12339 fields` (keyboard, joystick, one /KBRST; then receiver damage at the capture's end) — `releases/R0525_Disk_Image_IO/docs/gate4_board_sitting.md` | the first board run of the split port, and ADR-0070's comparison for it (`tools/board_compare.sh`, expecting `PASS over n fields`), is deferred to R0525's sitting (R0524 freezes on host evidence and 40/0 on both images). Owner: R0525 (its Gate 4 sitting); Francesco may call a separate sitting earlier. Trigger: that sitting. If it is **not held** — R0525 is abandoned or freezes without it — the row stays OPEN and is carried in every summary until Francesco holds a sitting or releases the row; it is never closed by lapse. If it **shows a divergence**, the split is trace-identical on the host but not on the board: R0524 is reopened by a **corrective release under Manifest §28.3**, which repairs the cause or, if the divergence is a changed observation, goes through a new ADR. |
| **R-IC-PORTCORE** (ADR-0068 A1) | OPEN | the port is one object on one core. Across cores, `count`, `recovering` and the recovery's words (`down`, `reset_pending`, `dev_pending`) need single-writer counters or epochs, and the status line's read of `refused` (`main.c:2091`) an atomic one; A1's split makes that change local to the host-group functions. **A core boundary also changes the pull semantics exactly at the corner A1 preserves**: a push made while the recovery runs finds the queue reopened mid-barrier (T11 (a)) and a `down` bit set during the recovery's BREAK scan is yielded in the same recovery (spec §2, T3 (e)); the Gate 0 variants V1 and V2 of T4 are what a snapshot at the barrier would do. *Components on Cores* therefore needs a **new ADR that changes an observation** (which push is seen at which boundary), not only counters or epochs. Owner: *Components on Cores*. Trigger: that milestone's Gate 0. |

## Carried, owned elsewhere (kept in view)

- *Components on Cores*: R-SK7-CORES, R-DN4, C-0067-CORES, **R-DN6** (the
  board's real-time shortfall: `ratio` 88–92 in play on `r0522-hash`, 96 on
  `r0522-bench` at the title; unattributed — the optional `r0472-ref`
  comparison sitting attributes it). Full text in the Skeleton's register.
- The Roadmap revision that admits NTSC: R-DN5.

| item | state | owner / trigger |
|---|---|---|
| *carried from the Reference (closed 2026-10-02)*: **R0510** present at vblank / 50 Hz | **R0510-A DONE 2026-10-02** (50 Hz: the beat gone); **R0510-B NEGATIVE the same evening and WITHDRAWN as default** — the sitting showed the top band worse, tearing inside the picture and the picture 0.77 s behind the music; the counters name two structural causes (a machine step can last 14 ms, so an in-loop poll misses the vsync by up to a field; the firmware's vsync tag returns ≥ 1.5 ms after the sync) — `r0510c-bench` (`AMINDS_VSYNC_ALIGN` OFF, 874,188 B, boot check 40/0) restores R0510-A for every sitting; **PARKED at Gate 0**: an asynchronous flip needs a timer interrupt (GIC source ruling, or the legacy routing to verify in the datasheet) or the cores — Francesco's choice (`releases/R0510_Present_At_Vblank/R0510_Present_At_Vblank.md`) | **Francesco's decision 2026-10-02: wait for presentation on another core (*Components on Cores*)** — R0510-B PARKED until that milestone; `r0510c-bench` is the sitting image; R0510-A's stationary band stands disclosed |
| *carried*: **R-PT8** | board finding | owner: Francesco — sittings |
| **R-WB1** Workbench stuck after a write-then-reboot (September, board) — **reproduced 2026-10-05 on the host on both the new machine and the Frozen Reference** with the card's diskette `~/Amiga_Floppy/card_wbtest_hang.adf` (`cd013e91…`): the frame constant from field 1,808; prime suspect `Expansion/.info` rewritten by the guest to a 16-byte size | **CLOSED on the host 2026-10-06** by R0530 (ADR-0023 A1: the level latch; the diskette boots on both machines) | was owner: R0530; **R-WB1-BOARD** — the write-then-reboot repeat on the board, owner: the next batched sitting (`r0530-bench`, `NEXT_BENCH_SITTING.md`), trigger: that sitting; a hang there reopens R-WB1 |
| *carried*: **R-BL-IDLE** and the Reference's residual register | held | read in `FROZEN_REFERENCE_MILESTONE_STATE.md` and `PLATFORM_INPUT_MILESTONE_STATE.md` |
