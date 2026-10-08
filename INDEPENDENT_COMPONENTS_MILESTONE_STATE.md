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
| **R0526** | Denise: the record's lifecycle and copy discipline — ADR-0066 Amendment A1 | **A1 RATIFIED by Francesco 2026-10-05** ("ratifico A1 ad ADR-0066, Q3 sì, Q4 sì, a b c d sì") after blind Gate 2 attempt 1 FAIL (citations) and attempt 2 PASS WITH CONDITIONS; **Gate 3**: rows and the full barrier hash `cmp`-equal to HEAD on the three titles, T-LEND/T-POISON/T-SLOT pass; **Gate 4** on `f9d3472a`: Oracle ε = 0, `verify` 0 `[FAIL]`, images 40/0, host cost −0.04 %; no board comparison owed; **FROZEN 2026-10-05** — A-0067-BACKEDGE Denise's part and R-IC-OBS-X (b) closed for the consumers; R-DN1, R-0068-FIFO restated open — `releases/R0526_Denise_Record/` |
| **R0527** | Paula's output: the component audit and the back-edges recorded — ADR-0067 Amendment A1 | **A1 RATIFIED by Francesco 2026-10-06** ("ratifico A1 ad ADR-0067, A sì") after blind Gate 2 attempt 1 FAIL (B1) and attempt 2 PASS WITH CONDITIONS; **Gate 3**: R15 (a)–(h), 35/35 mutants, six tests; no `src/` change; **Gate 4** on `b2cebdb6`: Oracle ε = 0, `verify` 30,881/0; no image, no sitting; **FROZEN 2026-10-06** — A-0067-AUDIT and A-0067-BACKEDGE (Paula) closed; R-PA1, C-0067-CORES to *Components on Cores*; R-PA3, O-AUDIO-DMA open — `releases/R0527_Paula_Output/` |
| **R0528** | presentation detached from the bus's clock — ADR-0072 | **ADR-0072 RATIFIED by Francesco 2026-10-06** ("ratifico ADR-0072, 1–7 sì"; Form H) after blind Gate 2 (Opus) attempts 1–2 FAIL and attempt 3 PASS WITH CONDITIONS; **Gate 3**: T-DIFF and T-PICT identical to HEAD on three titles; **Gate 4 host** on `d5420e39`: Oracle ε = 0, `verify` 30,882/0, images 40/0; Francesco's sitting 2026-10-07: no new artefact, `pres_inline=0`, cost −2.2 to −2.6 points (R-PRES-COPY fired → R0532); **FROZEN 2026-10-07** — `releases/R0528_Presentation/` |
| **R0529** | the disk swap in Amiga time: the drive left empty for N fields between eject and insert (R-IC-SWAPTIME), carrying R-IC-DISKPC — ADR-0071 | **ADR-0071 RATIFIED by Francesco 2026-10-04** ("ratifico ADR-0071, 1 sì, 2 sì, 3 sì, 4 sì": A alone, N = 100 fields, a gesture in the interval refused, the sitting's last immediate swap on copies) after blind Gate 2 (Opus, rule-14 deviation recorded) PASS WITH CONDITIONS; **Erratum E1 approved 2026-10-05** ("Approvo": the fifth intended difference, the load's re-anchor); **Gate 3 DONE**: T-ROM with Kickstart 1.3 — the crossing reproduced before, 0/0 after in 55 scenarios; T-DIFF-Z against R0525 with only the five intended differences; **Gate 4 host DONE** on `b0e17550` (Oracle ε = 0, `verify` 0 `[FAIL]`, images 40/0); Francesco's sitting 2026-10-05: swaps with 100 empty fields, no crossing, A and B across the power cycle — **FROZEN 2026-10-05** (R-IC-SWAPTIME, R-IC-DISKPC closed); the reboot after the writes hung, reproduced on the host on both machines → R-WB1 — `releases/R0529_Disk_Swap_Amiga_Time/docs/gate4_board_sitting.md` |
| **R0530** | Workbench hang after write-then-reboot (R-WB1): the CIA /IRQ → PORTS/EXTER latch follows the level — ADR-0023 Amendment A1 | **A1 RATIFIED by Francesco 2026-10-06** ("ratifico A1 ad ADR-0023, 1–6 sì") after blind Gate 2 (Opus) PASS WITH CONDITIONS; **Gate 3**: both machines, the Reference by base-plus-patch (`reference/corrections/R0530_level_latch.patch`), the R-WB1 diskette boots, goldens byte for byte; **Gate 4** on `3ebcf283`: Oracle ε = 0, `verify` 30,848/0, images 40/0; **FROZEN 2026-10-06**; tag **`frozen-reference-r0530`** (old tag kept); board repeat at the next sitting (R-WB1-BOARD) — `releases/R0530_Workbench_Hang/` |
| **R0531** | a sector lost on every saturated track write — ADR-0061 Amendment A2 | **A2 RATIFIED by Francesco 2026-10-08** ("[ra]tifico A2 ad ADR-0061, Q1–Q4 sì") after blind Gate 2 (Opus) PASS WITH CONDITIONS; **Gate 3**: both machines, the Reference's second recorded patch, census 0 losses; **Gate 4 host** on `2e6f0aac`: Oracle ε = 0, `verify` 31,211/0, images 40/0; tag **`frozen-reference-r0531`**; board repeat **PASS 2026-10-08** (walker 33/0, `gen` 26 = host, `wt_failures` 0, the reboot writes nothing, hash unchanged); **FROZEN 2026-10-08** — `releases/R0531_Lost_Sector/` |
| **R0532** | the window-only copy of presentation rows (R-PRES-COPY fired at R0528's sitting: −2.2 to −2.6 `ratio` points on State of the Art against the control) | **Gate 0 DONE 2026-10-07** (`releases/R0532_Window_Copy/`): the board's `memcpy` is a byte loop (`-mgeneral-regs-only`) — the copy explains the cost; window alone saves ~42 %, a word copy most of it; **Francesco decided (2026-10-07): window + word copy, the word copy in `freestanding.c`'s general `memcpy` (R-FREESTANDING-MEMCPY absorbed; `r0530-bench` no longer a like control, accepted), Gate 2 on Sonnet** (ADR-0072 Amendment A1); T-PICT with the window 0/30,065 flips differ; a sitting owed; Gate 1 next; **Gate 1 DONE**; **Gate 2** (Sonnet, blind): attempt 1 PASS WITH CONDITIONS (C1–C6), applied as revision 2 — the **tiered (alignment-respecting) `memcpy`** chosen by the orchestrator over the unaligned form (no dependency on SCTLR/MMU state; residual ~0.35 points [inferred]); 23,552/23,552 cases on the board compiler — **awaiting Francesco's ratification**; **ratified 2026-10-08 (ADR-0072 A1)**; Gate 3 DONE (`e5b3c7bd`), Gate 4 host DONE (`7f7effab`); **board Part A 2026-10-08: `r0532-bench` 1.5–1.8 `ratio` points BELOW `r0528-bench` → returns to Gate 3 by spec §9's pre-declared rule** (`docs/gate4_board_sitting_partA.md`): Denise's three row copies (3,648 B/line) were byte loops in r0528 too (dest−src ≡ 2 mod 4; the inline `ldp`/`stp` never ran) and are byte loops now; LTO regenerated 137 untouched 68000 handlers, so the split between copy cost and layout state (R0460) is undetermined; next remedy → ADR-0072 A2 (unaligned form, Denise/log buffer alignment, PMU on the bench line) for ratification; **ADR-0072 A2 (revision 7, tree `ddc24b88`) RATIFIED by Francesco 2026-10-08** ("ratifico A2 ad ADR-0072 (revisione 7): Q1 sì, Q2 sì, Q2b no, Q3 sì, Q4 no, Q5 sì (regola nel suo insieme, compresi lo scarto da C1 e il residuo del punto 2), Q5b sì, Q6 sì (parte R e seconda clausola tenuta), Q7 sì (hash obbligatorio)") after six blind Gate 2 attempts (Opus: 1–4 FAIL, 5 and 6 PASS WITH CONDITIONS; no seventh): **D1** `_Alignas(16)` on Denise's and the log's row buffers (the compiler's own 16-byte `ldp`/`stp` path; 23,586 → 1,883 instructions a line, 21,703 fewer; `sizeof(am_machine_t)` 1,486,008 → 1,486,032, the log 962,608 → 966,704), **D2** the PMU counters on every Kickstart status line and a wrap poll at every line boundary of the stage's loop (**amends ADR-0057 D2.2 and D6.0, annotated in place, with R0460's `pmu_instrument.md`**), **D3** the unaligned `memcpy` NOT adopted (R-MEMCPY-UNALIGNED's trigger changed), Q2b no (no copy bench), Q4 no (window not rounded outward), **Q5b yes: in R-PRES-COPY's closing test only `r⁺` is priced at 1/`IPC_C` (`Gc(20)`), applied in `specs/window_copy_r3.md` §6**; the next sitting (C, K, K-hash required, R; the second closing clause kept) is defined there; **Gate 3 of the remedy is next** (text: `docs/adr/0072-presentation-detached.md` Amendment A2; history: `releases/R0532_Window_Copy/docs/adr_history.md`); **A2 Gate 3 DONE** (`443065d0`, `16ffce03`, `2a5ffed6`; tier check K 1,883 against C 23,586 a line); **Gate 4 host DONE** (verify 31,211/0 on `2a5ffed6`, Oracle ε = 0, reference guard PASS); **board sitting owed**: `NEXT_BENCH_SITTING.md` §0000000000; **A2 sitting 2026-10-08 evening** (`docs/gate4_board_sitting_a2.md`): K **+7.17** points over C (inside [4.08, 8.52]; r +2.7e7, M −2.4e6; closing test holds), **+6.67 over R**; Part 3 `PASS over 10830 fields` after a transport `DAMAGED` line → **void by the ratified rule, repeat owed** unless Francesco rules; P4 (slightly more tearing on K) is Francesco's reading; **Part 3 repeated twice** (S3b void again by transport; S3c, 90 s as the spec states: `PASS over 4092 fields`); **FROZEN 2026-10-08**, R-PRES-COPY closed |

## Register — the rows this milestone owns

Carried from the Scanline Skeleton at its closure (2026-10-04), text as it
stood there.

| item | state | owner / trigger |
|---|---|---|
| **C-0069-FLD** in case (a) — a `RESET` instruction ending at a field's last clock — the board skips that field's presentation, pacing, input-port field steps, disk change and write-through, which run at the next field (a Platform Output convention, ADR-0069 D6, Decision 1(a)) | OPEN | owner: *Independent Components* (presentation's release); trigger: a title that executes case (a) |
| **A-0068-AUDIT** the board's reads of live machine state outside the boundary (the LED after every step, the status line, the drain) and the disk-image I/O inline at the field boundary (ADR-0068 D5, D7) | OPEN | owner: *Independent Components*; the input part PASSES (R0524, ADR-0068 A1); trigger (restated 2026-10-04, the milestone's Gate 0 consumed): **R0525's Gate 0** (disk-image I/O inline at the field boundary) and **R0528's Gate 0** (the LED, the status line, the drain) |
| **C-0068-RPO** the measurement images' one-time disk insert from the drain, a departure from ADR-0063 D1 (5) (ADR-0068 D7, Decision 1(c)) | **CLOSED 2026-10-04** by R0525 (classified, ADR-0068 A2.D8, as the named self-expiring exception E-RPO in the check; frozen 2026-10-04) | owner: *Independent Components*; trigger: its Gate 0, or the next release that changes those images(ADR-0068 A2 reopening trigger: the R-PO runners gain a line watch, or those images' disk use changes) |
| **A-0067-AUDIT** an open question for *Independent Components*, whose audit is "a structural check, not a test" (Roadmap line 298): whether Paula's host reads of the open record (ADR-0067 D3 clause (b)) pass it, or Paula's host schedule must move to closed records with re-partition by stamp, which would also require amending ADR-0056 A3.1/A3.5  | **CLOSED 2026-10-06** by R0527 (ADR-0067 A1; frozen 2026-10-06). **DECIDED by Francesco 2026-10-06** ("Sì spostiamo in Components in Core", answering R0523's Q2): ADR-0067 D3 (b)'s equivalence argument passes the milestone's structural audit for Paula's open-record reads on one core; the closed-records schedule moves to *Components on Cores* (with C-0067-CORES) — R0527 audits and records it, no schedule change | owner: **Independent Components**; trigger: its Paula release's Gate 0; consumed by R0527. Reopening trigger (ADR-0067 A1 Register): any divergence of X2–X4 or X6 when re-run as tests (back to Gate 1), or Francesco's reversal; residual C-0067-CORES is *Components on Cores*' |
| **R-PA1** Paula's samples carry their stamps inside the process only; a driver that does not step (`am_bus_elapse`, `am_bus_cpu_cycle`, `am_bus_settle`) receives them at line closes (ADR-0067); the owner also needs the clock of the boundary after the wrap, or a per-sample step index | OPEN | owner: *Components on Cores* — moved from *Independent Components* at R0527's freeze (2026-10-06; ADR-0067 A1 Register and R0527's release document: consumer check done, none in `src/` or `tools/`; *Independent Components* had held it since R0521's freeze, ADR-0069 §Register); trigger (ADR-0067 A1): C-0067-CORES's second option (a consumer of samples by stamp), which fires on neither A-0067-AUDIT's outcome nor, until that milestone, anything else — the sentence once cited as `0067:533-535` is now at `0067:537-539` (E-IC-CITE) |
| **R-0069-STAMP** ADR-0066 D3's exporter obligation for a title that executes a `RESET` instruction (the Reference's stamp for that row) is not implemented (`refexport.c`'s `on_line` uses the row's `vpos`) | OPEN | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a title that executes a `RESET` instruction |
| **R-0069-M2** the exporter's script insert loads into the inserted medium's buffer before ejecting: a second insert's eject decodes into the new bytes; a short read overwrites the inserted medium with no eject, insert or decode — both against ADR-0061 D6's exclusive-writer rule; pre-existing; left to its own release by ADR-0069 Decision 2 (§28.3) | **CLOSED 2026-10-04** by R0525 (fixed in both exporters at Gate 3, ADR-0068 A2.D7; folded in with Francesco's approval, A2 Decision 4; frozen 2026-10-04); its remainders are R-0070-SWAP and R-SW-EXP | owner: **Independent Components** (re-homed at the Skeleton's closure, 2026-10-04); trigger: a script with two inserts |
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
| **A-0067-BACKEDGE** the bus reads Paula's `ring_overflow`, `cursor.serial`, `samples_produced` and Denise's `row->valid` (R0523 F5); ADR-0067's "publishes nothing back" does not describe them | **CLOSED 2026-10-06**: Denise's part by R0526 (frozen 2026-10-05; the ratified form ADR-0066 A1.D4, R13), Paula's part by R0527 (frozen 2026-10-06; ADR-0067 A1, R15) — closed by ratification of the form, not by an audit pass; the cores' proof is *Components on Cores*' | owner: R0526 (Denise's), R0527 (Paula's); trigger: each release's Gate 0(both consumed). Reopening trigger: R13 or R15 fails, i.e. a read of a Denise or Paula word outside the listed reads (ADR-0066 A1, ADR-0067 A1 Registers) |
| **R-IC-OBS** no structural check forbids a read of another process's fields (R0523 F16) | **CLOSED 2026-10-04** by R0524 (`tests/check_component_observation.sh`, L1 within its stated limits; what it does not enforce is R-IC-OBS-X) | was owner: R0524 |
| **R-IC-ORACLE** the Oracle has no input or disk event and the barrier hash omits Denise's and Paula's outputs (R0523 F15) | OPEN | owner: the milestone; trigger: R0524's and R0525's Gate 4, R0526/R0527's Gate 0 |
| **R-IC-QUIET** `ks_quiet` is bound but `am_storage_status` has no caller | **CLOSED 2026-10-04** by R0525 (resolved at its Gate 3, S8.2: `ks_quiet` and the live `generation` pointer unbound, ADR-0068 A2.D8; frozen 2026-10-04) | owner: R0525; trigger: its Gate 3 |
| **E-IC-CITE** two ratified citations drifted: `refexport.c:215-216` → `257-258`; `main.c:2467-2530` → `2537-2621` (R0523 F17); the ADRs stay as ratified | OPEN | owner: the milestone; trigger: the next edit of the rows that cite them |
| **R-IC-SERIAL** the serial line's far end (Roadmap §9B lists it among the HAL-side models) does not exist in the tree; read as vacuous for this milestone by Francesco's decision (2026-10-06, "Q1 si") | OPEN (no release in this milestone) | owner: the release that builds a serial far end; trigger: a Roadmap item or a title that needs the serial port — it then joins the input port as a queue kind (ADR-0068 D7) |
| **R-TEST-WS** `write_sectors` (a frozen test using a shared card-image directory) fails intermittently under `ctest -j4` when another test touches the same directory; passes alone (seen at R0528's Gate 3; at R0532's Gate 3 also `disk_io_diff` and `swap_diff` under `ctest -j4`, each passing alone) | OPEN | owner: the milestone; trigger: the next release that edits a test using the shared card-image directory, or a second intermittent failure — the fix gives each such test its own directory |
| **R-FREESTANDING-MEMCPY** the board image's `memcpy` (`src/hal/rpi4/freestanding.c:74-86`) is a byte loop under `-mgeneral-regs-only`, about five instructions per byte; Denise's own row copy (3,648 B per row) and every other caller pay it (found by R0532's Gate 0) | OPEN — **absorbed into R0532 by Francesco's decision 2026-10-07** | owner: R0532; closes at its freeze — **A2 (ratified 2026-10-08) states the corrected fact for the freeze: the general `memcpy` does not speed Denise's copies; 16-byte alignment does (A2.D1)** |
| **R-MEMCPY-UNALIGNED** (ADR-0072 A1 Alternative 6; the unaligned 8-byte `memcpy`, with its DDI 0487 citations) | OPEN — **trigger changed by A2 (ratified 2026-10-08)**: not the next remedy (≈3,700 instructions a line against 1,883 for D1); reopened only if (a) a caller appears whose pointers cannot be 16-aligned by declaration and whose copy shows in the PMU's `inst` count, **and** (b) DDI 0487's rules on unaligned access to Normal memory with `SCTLR_EL1.A` = 0 (and to Device) and on `SCTLR_EL1` on a path that enters EL1 directly are checked into `docs/sources/` as verbatim extracts | owner: a later release of the milestone; trigger: (a) read from a sitting's `inst`; (b) a human fetches DDI 0487 |
| **R-ROW-ALIGN** (ADR-0072 A2) the 16-byte declarations of A2.D1 are a performance contract: a member added or reordered that breaks one is silent (the compiler takes a slower tier) | OPEN (new; pins in the Gate 3 patch: `offsetof` / `sizeof` / `_Alignof` asserts, `mutate_row_align.sh`, the image-level tier check in `specs/window_copy_r3.md` §2.3) | owner: R0532 until its freeze; then *Components on Cores*; trigger: the next edit of `am_denise_t` / `am_den_row_t` / `am_pres_row_t` |
| **R-LAYOUT-LOTTERY** (ADR-0072 A2; the instrument) the PMU on the Kickstart status line makes R0460's layout mechanism (≈6.3 % between images of one source, carried by branch mispredictions) readable on every sitting; recorded when P1 holds and the gain lies outside the interval 3.96 to 7.40 points or the copy's own gap `G(10)` exceeds `τ` in cycles and P3 attributes it (mispredicts at 10 to 20 cycles, the residual `r` at the declared 1/3 — Francesco's option (a), "keep 1/3 knowingly"), or a surplus is flagged or undetermined, or \|`r`\| ÷ 3 exceeds `τ` in cycles | OPEN (new) | owner: R0532 at its Gate 4 (records the numbers); **at its freeze the closure audit re-homes it into R0460's register row 1** (the live row is `PLATFORM_INPUT_MILESTONE_STATE.md:128`, owner Platform Output); trigger: the sitting of `specs/window_copy_r3.md` §6; then any cross-image performance comparison; **re-homed 2026-10-08 at R0532's freeze** into ADR-0057's register row 1 (as A2 says); this sitting: K against C, M = −2.4e6 and r = +2.7e7, both negligible |
| **R-UART-RX-DAMAGE** bytes lost or corrupted on the capture's receive path (USB-serial adapter, driver or host tty) about 3.5–4 min into long `r0532-hash` captures (S3 after `t=215s`, S3b after `t=235s`: NULs, a lost line); the board's counters clean (`tx_stalls=0`, `bh_drops=0`) | OPEN (new, 2026-10-08) | owner: the next sitting that needs a capture longer than 3 minutes; trigger: such a sitting is planned (the spec's stop at 3,000 fields avoids it). Source: `releases/R0532_Window_Copy/docs/gate4_board_sitting_a2.md` |
| **R-IC-SWAPTIME** the disk-swap gesture exchanges the diskette in zero Amiga time: a guest write in flight at the eject continues onto the incoming diskette (R0525 sitting, Part B: blocks 1195–1196 of `MonkIsla.adf` became `wbtest.adf`'s and were persisted); present since R0479's gesture | **CLOSED 2026-10-05** by R0529 (board: 100 empty fields per swap, `swapb.adf` unchanged) | owner: a new release of this milestone (§28.3; the swap as an Amiga-time event — a new ADR, it changes what the guest observes); trigger: opened 2026-10-04 |
| **R-IC-DISKPC** R0525's write-through has not been seen across a power cycle on the board (Part B's step 7 not reached); R0482's sittings saw the same semantics persist | **CLOSED 2026-10-05** by R0529's sitting (A and B on the card after a power cycle) | owner: R-IC-SWAPTIME's release, its sitting (the disk part redone); trigger: that sitting |
| **R-IC-OBS-X** what `tests/check_component_observation.sh` does not enforce (ADR-0068 A1, restated for disk by A2, for Denise by ADR-0066 A1, for Paula by ADR-0067 A1, for the sink by ADR-0072): (a) state reached through a call into another unit (an accessor or function returning or reading global state: R1 matches identifiers by prefix, R6 objects by name); (b) the consumer writing into the record (R0523 F3, Denise); (c) the bus reading its consumers' state back (F5; A-0067-BACKEDGE); (d) L2; (e) R3 accepts a file-scope `static const T *p` as `const`; (f) R4d does not see a libc call on the whole port (`memset(port, …)`); (g) the exporter's script loader, inline in `rx_run`; (h) the board's reads at the LED, the drain and the status line other than `refused` (A-0068-AUDIT); **(i)** (new, ADR-0066 A1.D8) eight items, cited (i)(i)–(i)(viii): the producer's stores into a closed record outside the two units; `release` only after a successful `peek`; execution order as against source order, beyond the paths T-LEND drives; a sink's retention of a borrowed pointer after `on_line`; memory ordering across cores; the cursor's exemption from `am_denise_reset` and its clearing at reset-only processing; the flag read at the right time; a record reached through a byte-pointer or `void *` alias — and the **single-slot cursor** (`cont_serial`, `cont_hpos`, `cont_n`: an overwrite is possible on the deferred schedule only, outside the continuation's contract at HEAD; the erasure direction is closed) | OPEN. **Closed:** (b) for the consumers' units by R0526 (R12; frozen 2026-10-05) and for Paula's unit by R0527 (R12; frozen 2026-10-06); (c) for Denise by R0526 (R13) and for Paula, within R15's pins, by R0527 (ADR-0067 A1; frozen 2026-10-06) — by ratified form, not by an audit pass; (h) by R0528's R18 (ADR-0072), **closing with R0528's freeze** (not yet frozen; the board's reads other than E-REFUSED and E-STATUS-GEN were R0528's, ADR-0068 A2). **Restated:** (a) and (g) for disk (ADR-0068 A2: the card adapters' `const` cast is not a row; the loader is covered in shape by row (14)); (i) re-read for Paula (ADR-0067 A1.D6: her stores, one at the open and the test-only whole-record copy), (i)(iv) restated for the log's slot (ADR-0072 D4); (v) memory ordering across cores stays *Components on Cores'*. **Open:** (a), (d)–(g), (i) | owner: *Independent Components*, then *Components on Cores* (ADR-0072); trigger: each later release's Gate 0 re-reads the list for its own component and either adds the rule or restates the item (R0525–R0527 done; R0528's pending its freeze); the milestone's closure restates what remains. Sources: `docs/adr/0068-hal-models-at-the-barrier.md` A1 and A2 Registers; `docs/adr/0066-denise-process.md` A1 Register; `docs/adr/0067-paula-output.md` A1 Register; `docs/adr/0072-presentation-detached.md` Register |
| **R-0524-BOARD** the first board run of the split port, and ADR-0070's comparison for it (`tools/board_compare.sh`, expecting `PASS over n fields`), deferred to R0525's sitting; R0524 froze on host evidence and 40/0 on both images (ADR-0068 A1) | **CLOSED 2026-10-04** by R0525's sitting, Part A: `PASS over 12339 fields` (keyboard, joystick, one /KBRST; then receiver damage at the capture's end) — `releases/R0525_Disk_Image_IO/docs/gate4_board_sitting.md` | owner: R0525 (its Gate 4 sitting; Francesco may call a separate sitting earlier); trigger: that sitting. Had it not been held the row would have stayed OPEN and been carried in every summary until Francesco held a sitting or released it, never closed by lapse; had it shown a divergence, R0524 would have been reopened by a corrective release under Manifest §28.3 (repairing the cause, or through a new ADR if the divergence were a changed observation) (ADR-0068 A1 Register) |
| **R-IC-PORTCORE** the input port is one object on one core. Across cores, `count`, `recovering` and the recovery's words (`down`, `reset_pending`, `dev_pending`) need single-writer counters or epochs, and the status line's read of `refused` (`main.c:2091`) an atomic one; A1's split makes that change local to the host-group functions. **A core boundary also changes the pull semantics exactly at the corner A1 preserves**: a push made while the recovery runs finds the queue reopened mid-barrier (T11 (a)) and a `down` bit set during the recovery's BREAK scan is yielded in the same recovery (spec §2, T3 (e)); the Gate 0 variants V1 and V2 of T4 are what a snapshot at the barrier would do (ADR-0068 A1) | OPEN | owner: *Components on Cores*, which therefore needs a **new ADR that changes an observation** (which push is seen at which boundary), not only counters or epochs; trigger: that milestone's Gate 0 |

**Rows entered 2026-10-07 (closure-audit repair).** Registered by the release
documents and ratified ADRs of R0524–R0530 but never entered here; text, state,
owner and trigger as the cited source gives them (where a source gives no owner
or trigger, the cell says so). R0528 is parked, so its rows are as ADR-0072
ratified them. Source paths are relative to the repository root; "release doc"
is `releases/RXXXX_Name/RXXXX_Name.md`, "Register rows".

*R0524 — ADR-0068 A1*

| item | state | owner / trigger |
|---|---|---|
| **E-REFUSED** a named exception of `tests/check_component_observation.sh` row (9): the status line's read of the port's `refused` count (`main.c:2091`) | OPEN until R0528's freeze; ADR-0072 (Q2 admitted 2026-10-06) makes it a member of class (I) of D9's list, its pin in row (9) standing, R-IC-PORTCORE's atomic `refused` unchanged | owner: R0528 until its freeze, then *Components on Cores*; trigger: R0528's classification of the status line (ADR-0068 A1), restated by ADR-0072: the next edit of the status line. Source: `docs/adr/0068-hal-models-at-the-barrier.md` A1 Register (A-0068-AUDIT row); `releases/R0524_Input_Host_Halves/specs/input_halves.md` R8 and row (9) ("owner R0528"); `docs/adr/0072-presentation-detached.md` Register |

*R0525 — ADR-0068 A2 (ratified 2026-10-04; release doc frozen 2026-10-04)*

| item | state | owner / trigger |
|---|---|---|
| **R-IC-DISKCORE** the disk-image unit is one object on one core; across cores the mirror's words (`mirror`, `pub_gen`, `pub_seq`) and the lend word need a seqlock or per-sector epoch so that `persist` sees a whole boundary's publication, and a core boundary changes G7's "content at that boundary" and G2's one-field bound unless the publication is atomic per boundary — *Components on Cores* needs a decision (an ADR) on what persistence may see; **extended by ADR-0071**: the swap unit is one context, the countdown stays with the machine-facing insert and needs no mirror, but that decision must include the interval's lend across boundaries | OPEN | owner: *Components on Cores*; trigger: that milestone's Gate 0. Source: `docs/adr/0068-hal-models-at-the-barrier.md` A2 Register; `docs/adr/0071-disk-swap-in-amiga-time.md` Register (extension); release docs R0525, R0529 |
| **R-IC-DISKSTOP** the swap's ≈ 0.82 s stop stays: the second buffer, a two-file storage unit and a load sliced across boundaries are what would shorten or overlap it, each a change of a failure outcome or of timing | OPEN | owner: *Components on Cores*; trigger: its Gate 0, or a sitting at which Francesco judges the stop unacceptable (ADR-0059 A2-W3's own trigger). Source: `docs/adr/0068-hal-models-at-the-barrier.md` A2 Register; R0525 release doc |
| **R-IC-ADFSIZE** the exporters (and the research drivers) accept an image larger than 901,120 bytes, silently truncated (`load_file`'s `fread(…, cap)`, `refexport.c:194-198`; X5), where the board refuses any other size (`am_storage_rpi4.c:817-820`); matters before a board swap is replayed (R-0070-SWAP); not bundled (§28.3) | OPEN | owner: R-0070-SWAP's release; trigger: a script or `--adf` with a file of another size, or that release. Source: `docs/adr/0068-hal-models-at-the-barrier.md` A2 Register; R0525 release doc |
| **R-IC-DISKBOARD** no board evidence exists for the retry and refusal code: a card failure has never been exercised on the board (`wt_failures=0` in every recorded sitting), so the retry cadence, the swap's refusal with its WARNING, the equal-content settling and the partial-failure path are host-tested with injected failures only (T-G3, T-G4 (ii), T-DIFF, T-DIFF-C) | OPEN; never closed by lapse | owner: the *Independent Components* milestone; trigger: the first sitting with `wt_failures>0` — the capture's `wt_failures`, the retry's fields and any `[R0479] WARNING` are then read against T-DIFF's expectations and recorded here. Source: `docs/adr/0068-hal-models-at-the-barrier.md` A2 Register; R0525 release doc |
| **E-STATUS-GEN** a named exception of check row (15): the status line's read of the live medium's `generation` (`guest.c:1141-1143`) | OPEN until R0528's freeze; ADR-0072 (Q2 admitted) makes it a member of class (I) of D9's list | owner: R0528 (until its freeze, then *Components on Cores*, ADR-0072); trigger: R0528's classification of the status line, which removes the exception (ADR-0068 A2), restated by ADR-0072: the next edit of the status line. Source: `docs/adr/0068-hal-models-at-the-barrier.md` A2 Register and its inline ADR-0072 annotation; `docs/adr/0072-presentation-detached.md` Register |

*R0526 — ADR-0066 A1 (ratified 2026-10-05; release doc frozen 2026-10-05)*

| item | state | owner / trigger |
|---|---|---|
| **E-PROF** a named exception of check row (7): the PMU engine-profile build (`-DAMINDS_ENGINE_PROFILE`) counts cycles per engine, Denise's included, through one global; absent from every shipped image and every host link | OPEN — kept (Francesco, "Q4 sì", 2026-10-05), restated with a structural expiry (A1.D8) | owner: R0526 until its freeze, then *Components on Cores*; trigger: that milestone's Gate 0; any failure of the expiry assertions (the profile reaching a host link or a shipped image); or Francesco's retirement of the instrument (Q4), which deletes the exception and Denise's profile macros together. Source: `docs/adr/0066-denise-process.md` A1 Register and Decisions 2; `releases/R0526_Denise_Record/R0526_Denise_Record.md` |
| **R-DN-RING** G2's silent drop: HEAD's silent overwrite of a full two-slot row ring | **CLOSED 2026-10-05** — opened and closed inside R0526 (A1.D2 (d)); closing evidence T-SPSC's full-ring case, R13 and the mutant that restores the overwrite | owner: not given by `docs/adr/0066-denise-process.md` A1 Register or the R0526 release doc (opened and closed in R0526); reopening trigger: a ring write that is not guarded by the full test (R13 or T-SPSC fails) |
| **R-DN-FLAG** G3: every capacity flag is terminal — no recovery short of re-initialising the machine; **extended by ADR-0067 A1 to Paula's flag and to R-PA3's failure** (terminal for the machine for the flag, for the line for R-PA3, until re-attach) | OPEN; a recovery path is its own decision (A1 Decision Q3), not made | owner: the milestone (*Independent Components*); trigger: a sitting or a harness that reaches `AM_ERROR_CAPACITY` and needs to continue (today none: the board stops). Source: `docs/adr/0066-denise-process.md` A1 Register; `docs/adr/0067-paula-output.md` A1 Register |

*R0527 — ADR-0067 A1 (ratified 2026-10-06; release doc frozen 2026-10-06)*

| item | state | owner / trigger |
|---|---|---|
| **R-PA6** the bus's synchronous protocol reads of class D: `bus_pa_through`'s loop control (the status of `am_paula_process` included) and `machine_paula_idle` | OPEN | owner: *Components on Cores*; trigger: C-0067-CORES's Gate 0 (they vanish when Paula owns her cursor; what replaces them is that milestone's schedule). Source: `docs/adr/0067-paula-output.md` A1 Register; R0527 release doc |
| **R-X2-TAIL** (new at Gate 1) T-OPEN-EQ's checkpoints covered a prefix (94.7–96.2 %) of each stream, not the whole | **CLOSED on evidence** at R0527's revision 2 (2026-10-06): the deferred run's hash at the host's exact total sample count equals the host's whole-stream hash on all three titles; nothing is carried to *Components on Cores* | owner: not given by `docs/adr/0067-paula-output.md` A1 Register or the R0527 release doc (opened at Gate 1, closed inside R0527); reopening trigger: T-OPEN-EQ's exact-total assertion fails at Gate 3 |
| **R-X6-CTRL** (new at Gate 1) the control for X6 (poisoning the live head) | **CLOSED on evidence** at R0527's revision 2 (2026-10-06): the control is re-obtained and on file (`docs/gate0_scratch/x6_head_poison_control.txt`; poisoning the live head ends *Workbench 1.3* at once with `ERROR machine line failed at field 0`) | owner: not given by `docs/adr/0067-paula-output.md` A1 Register or the R0527 release doc (opened at Gate 1, closed inside R0527); reopening trigger: T-TAIL does not find that line in the run's `--out` text — X6 is then withdrawn as evidence and the release returns to Gate 1 |

*R0528 — ADR-0072 (ratified 2026-10-06; R0528 PARKED, not frozen)*

| item | state | owner / trigger |
|---|---|---|
| **R-PRES-INSTR-CORES** class (I)'s reads of Denise's private `colour[0]` and the live medium's `generation` are races on cores, beyond R-IC-PORTCORE's `refused`; class (B)'s reads are the driver's own at the barrier | OPEN (new) | owner: *Components on Cores*; trigger: its Gate 0. Source: `docs/adr/0072-presentation-detached.md` Register; `releases/R0528_Presentation/R0528_Presentation.md` |
| **R-IP1** (ADR-0058 A2.D2) a wrap-spanning step draws the new field's window rows with the previous field's parity (`fb_on_line` reads `fb->lace` and `fb->field_parity` per row, `am_fb_rpi4.c:620, 640`) | OPEN — stays not narrowed and not closed (Form H, HEAD's picture; the parity is set after the drain); Form C would have closed it by construction for the Kickstart image (unmeasured) | owner: *Components on Cores* (Platform Output closed 2026-09-13, so a live owner is needed; the exposure belongs to the schedule that milestone redoes when it places presentation on a core); trigger: ADR-0058's own, "any capture with `max_step_cck` above 44 lines × 227 CCK ≈ 10,000 on a laced display". Source: `docs/adr/0072-presentation-detached.md` Register; R0528 release doc |
| **C-IP2** (ADR-0058 A2.D2) a value the field did not use (LACE written between a wrap and the step's end) | **CLOSED for a logged machine** (the HAL's parity is the wrap tick's, ADR-0072 D6); unchanged OPEN for a machine without a log | owner: *Components on Cores* (as R-IP1); trigger: a program observed writing LACE between a wrap and the step's end, on a machine without a log. Source: as R-IP1 |
| **C-PRES-MIX** (new) HEAD's presented frame on a step that spans a wrap, non-laced: the new field's top rows over the old field's, the other buffer keeping the rows of two fields earlier — measured on *State of the Art* (1,074 steps, 1,029 of 12,800 flips differ from the coherent form), none on the other two titles | OPEN (Form H, Q7); Form C is ADR-0072 Alternatives 13 | owner: *Components on Cores* (the coherent frame is the shape a presentation process on another core takes; R0510-B waits there); trigger: Francesco's wish, a sitting in which he sees the mixed frames, or *Components on Cores'* Gate 0. Source: `docs/adr/0072-presentation-detached.md` Register; R0528 release doc |
| **R-PRES-FULL** the inline drain on a full log (named, expiring exception E-PRES-FULL, ADR-0072 Q4): only `fb_on_line`, `fb_on_frame` (a no-op, `am_fb_rpi4.c:732`) and the audio sink run inside the clock; the governor stays at `ks_field`, after the step; on cores it would be a wait, which §17.3 forbids | OPEN; E-PRES-FULL expires at *Components on Cores* | owner: *Components on Cores*; trigger: its Gate 0, or any `inline_drains` above 0 on the acceptance set or in a sitting. Source: `docs/adr/0072-presentation-detached.md` Register and Decisions 4; R0528 release doc |
| **R-PRES-CORES** the log's single-writer words, release/acquire ordering and the `draining` flag across cores | OPEN (new) | owner: *Components on Cores*; trigger: its Gate 0. Source: ADR-0072 Register; R0528 release doc |
| **R-PRES-COPY** the copy's cost on the board; remedy: the window-only copy (a release of its own if the trigger fires: §28.3's "new technical specifications are required", the per-sink copy range of Alternatives 2) | OPEN (new); read at the batched sitting | owner: R0528 (its Gate 4 reads the sitting and its freeze records the figure); the remedy's release when opened; trigger: `ratio` one point or more below the control at the same title and the same `t=` (specification, §9). Source: ADR-0072 Register; R0528 release doc — **R0532: remedy A1 executed (window + tiered `memcpy`); the sitting of 2026-10-08 left it open (−1.5 to −1.8 points against `r0528-bench`); A2 RATIFIED 2026-10-08 (second remedy, D1 alignment): it now CLOSES only if P1, V, P4 and the required board-hash part hold, the outcome is not a shortfall, the closing test `Gc(20)` ≤ `τ` in cycles holds (`Gc(20)` = `Y_K` + 20·`M⁻` + `r⁺` ÷ `IPC_C` − (`Y_C` − `dI_s` ÷ 3): the copy alone, favourable terms given back, `r⁺` at 1/`IPC_C` — Q5b, ratified; it RELAXES attempt 4's C1, disclosed and accepted in Q5), no layout-assisted flag, Part R (the `r0528-bench` tree plus the instrument) shows K above R by more than 1 point, and the ratified second clause is kept (K not more than one point below `logs/r0528_P1.log` from line 180, the unlike `r0530-bench` control); otherwise it stays open. Text: ADR-0072 Amendment A2, Register**; **CLOSED 2026-10-08 by R0532's A2 sitting**: the ratified closing text holds (copy-alone test Gc(20) = −2.20e8 ≤ τ; Part R run, K +6.67 over R; the second clause, 83.17 against 78.83; P4 and Part 3 hold); `releases/R0532_Window_Copy/docs/gate4_board_sitting_a2.md` |
| **R-PRES-DEFER** a logged machine runs the host schedule only; the deferred schedule has no log | OPEN (new) | owner: *Components on Cores*; trigger: its Gate 0, or a request to log on the deferred schedule. Source: ADR-0072 Register; R0528 release doc |
| **C-PRES-ERR** the rows of a failed step wait for the next drain (D3): HEAD's in-clock sinks received the failed step's rows and samples at the hooks before the step failed, the log withholds the whole step; both drivers halt on a step error, so nothing is presented after it | OPEN (new) | owner: *Independent Components*; trigger: a driver that continues and presents after a step error (both halt today). Source: ADR-0072 Register; R0528 release doc |
| **C-PRES-PICT** the Platform Output convention Q7 decides: what one presented frame holds on a step that spans a wrap | **DECIDED by Francesco 2026-10-06** (Q7): HEAD's mix, Form H; R0528 records the decision at its freeze | owner: *Independent Components* (classified as a Platform Output convention, as C-0069-FLD is); trigger: a later change of the answer is a release of its own. Source: ADR-0072 Register and Decisions 6; R0528 release doc |
| **C-PRES-2WRAP** (not opened) a step across two wraps would run the field work once per wrap under Form C; under Form H it does not arise; none on the three titles (X10) | NOT OPENED (Form H stands) | owner: not given by ADR-0072 Register (its release doc: "this milestone, then *Components on Cores*"); trigger: Form C's adoption (the release doc: `max_step_cck` at or above one field). Source: ADR-0072 Register; R0528 release doc |

*R0529 — ADR-0071 (ratified 2026-10-04; release doc frozen 2026-10-05)*

| item | state | owner / trigger |
|---|---|---|
| **C-SW1** the swap interval's value, 100 boundaries (2.0 s), above the 26-boundary floor — a convention, not a derivation | OPEN (new) | owner: **Francesco**; trigger: his recollection of a real swap, or a title or a hardware observation that needs another value; a value below the floor returns to an amendment of D2. Source: `docs/adr/0071-disk-swap-in-amiga-time.md` Register; `releases/R0529_Disk_Swap_Amiga_Time/R0529_Disk_Swap_Amiga_Time.md` |
| **R-SW-POLL** the floor is the larger of two bounds (D2(b)): Kickstart 1.3's idle poll of DF0 measured at 25 fields on the model (not original-hardware evidence; an idle guest only) and the longest DMA write at the drive's word time (25.91 PAL fields, computed) | OPEN (new) | owner: the milestone; trigger: any observation of a real A500's DF0 cadence, a Kickstart other than 1.3 in the acceptance set, a change of the video standard, or a change of the drive's word time — the floor is then re-derived. Source: ADR-0071 Register; R0529 release doc |
| **R-SW-WRITE-EMPTY** that a write with no diskette completes and raises `DSKBLK` is an interpretation (ADR-0061 D4.2; Gate 0 S2.2), **so is I-DM4** (no INDEX pulse without a medium; ADR-0061's row, owner Platform Input), which the interval now exercises on every swap: a guest that times INDEX during the interval sees none | OPEN (new) | owner: the milestone (I-DM4's own row stays Platform Input's); trigger: hardware evidence of what Paula does with no drive, or of what a drive's INDEX does with no diskette, or a guest that times INDEX in the interval. Source: ADR-0071 Register; R0529 release doc |
| **R-SW-LOSS** a write in flight at the eject is lost from the outgoing diskette (D8) | OPEN (new); Francesco decided A alone (Decisions, 1) | owner: **Francesco** (B's interlock is his decision); trigger: a sitting or title in which the loss is judged unacceptable, which would reopen B or C. Source: ADR-0071 Register; R0529 release doc; `releases/R0529_Disk_Swap_Amiga_Time/docs/gate4_board_sitting.md` (step 6 not run: tested on the host only) |
| **R-SW-INSERT-WRITE** a write armed during the interval and still running at the insert reaches the incoming diskette by the drive model's own mechanism (D8); what a real drive does is not in the corpus | OPEN (new) | owner: the milestone; trigger: hardware evidence, or a title or sitting in which such a write is seen; T-X characterises the model's behaviour meanwhile. Source: ADR-0071 Register; R0529 release doc |
| **R-SW-BURST** nine swaps in R0525's log for three gestures reported, unexplained | OPEN — **not reproduced** at R0529's sitting (two gestures, two swaps), stays open with its trigger | owner: R0529's sitting (instrumentation, D10); closes when a capture's gesture lines match Francesco's count or name the cause, otherwise a release of its own (§28.3), owner the milestone; trigger: a log with two gesture lines inside N fields. Source: ADR-0071 Register; R0529 release doc; `…/docs/gate4_board_sitting.md` Register |
| **R-SW-EXP** the exporter's single-event insert over a present diskette is a zero-time swap by the script's choice (D10) | OPEN (new) | owner: R-0070-SWAP's release; trigger: a script that uses it, or the first comparison of a swap. Source: ADR-0071 Register; R0529 release doc |
| **R-SW-INSERT-STOP** the insert at B0+N stops the bus for about 5 ms [inferred from the hash image's `insert_us=4809`], unmeasured on the bench image | OPEN per R0529's freeze line; **sitting evidence**: `insert_us=3878` at gesture 1 of R0529's sitting, below the trigger (not fired); the row was not listed in the sitting's register | owner: R0529's sitting (`insert_us` in the line); trigger: a reading of 19,967 µs or more, which re-anchors the governor by A3.2 (4) and is recorded. Source: ADR-0071 Register; R0529 release doc; `…/docs/gate4_board_sitting.md`. Resolution proposed in the closure audit, group A |
| **R-SW-WORKBENCH** what the Workbench shows during the interval (requesters, icons) is unobserved: Gate 0's guest ran under the CLI only (S4.4 (5)) | OPEN per R0529's freeze line; **sitting evidence**: the Shell window flashes and a diskette icon appears; both round trips completed and `dir df0:` showed `Cbis`, so no requester blocked steps 4–5 | owner: R0529's sitting records it; trigger: a requester that blocks the round trip of steps 4–5 — an amendment of the interval or of the sheet. Source: ADR-0071 Register; R0529 release doc; `…/docs/gate4_board_sitting.md`. Resolution proposed in the closure audit, group A |

*R0530 — ADR-0023 A1 (ratified 2026-10-06; release doc frozen 2026-10-06)*

| item | state | owner / trigger |
|---|---|---|
| **R-0023-I5** the CIA /IRQ level latch is an **interpretation**: the lines' level-sensitivity is primary-sourced (AHRM nodes 029F, 02B1); the INTREQ latch's re-assert after a clear written while the line is low is not stated by any node | OPEN, hypothesis-grade | owner: **Francesco**; trigger: an original Amiga 500 (the card's hang diskette booted there — gross outcome only, the admitted original-software evidence class), or an admitted source stating Paula's PORTS/EXTER latch; if the hardware hangs or the source says edge, I-5 is reopened and the Reference corrected back. Source: `docs/adr/0023-interrupt-backbone.md` A1 Register; `releases/R0530_Workbench_Hang/R0530_Workbench_Hang.md` |
| **R-0023-TIMING** the re-assert lands in the same colour clock as the INTREQ write (A1.D2): a timing convention no source gives, chosen under §7.3 and matched by both cross-checks | OPEN, disclosed convention | owner: **Francesco**; trigger: an admitted source or hardware evidence on when INTREQ's PORTS/EXTER bit re-asserts after a clear while the line is low, or any release that makes a sub-colour-clock reader of INTREQ observable; if another timing results, the two write-path statements per tree change or go, the barrier-stream comparison of Gate 1 is repeated and the Reference is corrected again by a new patch. Source: as R-0023-I5 |
| **R-0023-PREV** `irq_prev_a`/`irq_prev_b` observed but read by no decision (A1.D4) | OPEN, disclosed | owner: the next release that changes the barrier hash's field list (ADR-0069); trigger: that release's Gate 0 sweeps this row and removes the fields with the hash-layout change, or Francesco asks. Source: `docs/adr/0023-interrupt-backbone.md` A1 Register and Decisions 2 |
| **R-0023-SERVERS** a second driver of INT2\*/INT6\* is not modelled (A1.D1 (ii)) — *not in the audit's † list; entered by this repair from the same register* | OPEN, disclosed | owner: any release that gives the expansion connector a real driver of those lines (ADR-0023 D4 (i) names the same trigger for `external_ipl`); trigger: that release. Source: `docs/adr/0023-interrupt-backbone.md` A1 Register |
| **R-0023-REFID** the Reference is `8aa205e5` + `R0530_level_latch.patch`; `check_reference_frozen.sh` retargeted; README correction list; two tags — *not in the audit's † list; entered by this repair from the same register* | OPEN until Gate 4 shows the retargeted check passing and failing on tampered copies; **closing condition met** per R0530's release doc (Gate 3: fails on tampered copies; Gate 4 on `3ebcf283`: PASS) — the freeze line does not list the row: confirm at the milestone's closure | owner: R0530 Gate 3/4; trigger: any later Reference-correcting release adds a second patch in `reference/corrections/` and the script's loop covers it. Source: `docs/adr/0023-interrupt-backbone.md` A1 Register; R0530 release doc, Gates 3–4 |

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
| **R-WB1** Workbench stuck after a write-then-reboot (September, board) — **reproduced 2026-10-05 on the host on both the new machine and the Frozen Reference** with the card's diskette `~/Amiga_Floppy/card_wbtest_hang.adf` (`cd013e91…`): the frame constant from field 1,808; prime suspect `Expansion/.info` rewritten by the guest to a 16-byte size | **CLOSED on the host 2026-10-06** by R0530 (ADR-0023 A1: the level latch; the diskette boots on both machines) | was owner: R0530; **R-WB1-BOARD — CLOSED 2026-10-07** (R0528/R0530 sitting, Part 1: Workbench booted after the writes) — was: the write-then-reboot repeat on the board, owner: the next batched sitting (`r0530-bench`, `NEXT_BENCH_SITTING.md`), trigger: that sitting; a hang there reopens R-WB1 |
| *carried*: **R-BL-IDLE** and the Reference's residual register | held | read in `FROZEN_REFERENCE_MILESTONE_STATE.md` and `PLATFORM_INPUT_MILESTONE_STATE.md` |

## Closure audit (prepared 2026-10-07, for Francesco's closure decision)

**Everything below is a proposal; nothing is applied until Francesco closes the
milestone.** Rows marked **†** are registered in a release document or ratified
ADR (source named); they were never entered in this file's register until the
repair of 2026-10-07 (see *Inconsistencies found*, below); every other row id was
in the register already.

**The Roadmap's acceptance** (v2.1 §9B, per release: the acceptance set passes
the Oracle; the component observes nothing outside Manifest §17.3 (a)–(d), a
structural check, not a test), release by release:

| release | Oracle (ε = 0, two runs identical) | structural check | verdict |
|---|---|---|---|
| **R0524** input halves | met on `833de0eb`; the Oracle is blind to input (no events in the acceptance set), so the stand-ins carry it: `test_input_halves` 26/0, 0 divergent seeds of 400, and the board comparison (R-0524-BOARD closed by R0525's sitting, `PASS over 12339 fields`) | `check_component_observation.sh` R1–R8, 59/59 mutants | **MET** |
| **R0525** disk-image I/O | met on `1a040dfa`, `verify` 0 `[FAIL]`, images 40/0; blind to disk events (stand-ins: T-DIFF 0 of 400, the board sitting Part A) | disk row of the same script; A-0068-AUDIT's disk part passes | **MET**; its sitting's Part B found the zero-Amiga-time swap, repaired by the corrective release R0529 (ADR-0071, frozen 2026-10-05) |
| **R0526** Denise | met on `f9d3472a`, rows and the full barrier hash `cmp`-equal to HEAD on the three titles, `verify` 0 `[FAIL]`, images 40/0; no board comparison owed | R12–R14; back-edge form ratified (A1.D4) | **MET** |
| **R0527** Paula's output | met on `b2cebdb6`, `verify` 30,881/0; no `src/` change, no image, no sitting | R15 (a)–(h), 35/35 mutants; the open-record read decided by Francesco (Q2, 2026-10-06) | **MET** |
| **R0528** presentation | met **on the host** on `d5420e39`: `acceptance.sh` ε = 0 on the three titles, barriers identical (3,993,600 / 3,744,735 / 1,872,000), `verify` 30,882/0, images 40/0, T-DIFF byte-identical, T-PICT equal to HEAD flip by flip | row (17) R14, R16–R18, 34/34 row mutants and 7/7 code mutants | **MET on the host; NOT FROZEN** — the board sitting is owed (below) |
| serial line's far end | vacuous: it does not exist in the tree; **Francesco's decision 2026-10-06 ("Q1 si")** — no release; the release that builds a far end defines its interface (R-IC-SERIAL) | — | **VACUOUS by decision** |

The structural check is L1 within its stated limits (R-IC-OBS-X); the Roadmap
asks for exactly that, and the limits are restated in group D.

**Still owed:** (1) the batched sitting `NEXT_BENCH_SITTING.md` §00000000 —
Part 1 `r0530-bench` (the write-then-reboot repeat, R-WB1-BOARD) and Part 2
`r0528-bench` (the presentation, with the *State of the Art* control, and the
`ratio` figure that R-PRES-COPY†'s trigger reads); (2) R0528's Gate 5 freeze after
the sitting; (3) Francesco's closure decision. The milestone cannot close
before (1) and (2) without leaving group E open.

**The next milestones.** *SMP Substrate* (Roadmap v2.1 §9B) **cannot open
without a source ruling from Francesco** on three things the two admitted host
sources do not cover: the firmware's core parking (which `boot.S` itself calls
undocumented), `CPUECTLR_EL1.SMPEN` (the Cortex-A72 TRM) and the GIC (its own
Arm manual); the project's earlier multi-core design document is not an input.
Its acceptance is a go/no-go on the per-line critical path, and **a no-go stops
the track** ("an honest number"): *Components on Cores* would then never open,
and every row proposed below for it would need a new owner at that point. That
is the cost of the proposal and the reason each row below states its trigger,
which fires on its own evidence whichever milestone holds the row. *Components
on Cores* opens only after SMP Substrate's go.

**A — resolved (7): five already closed in the register on 2026-10-07 from their frozen release documents; two proposed for closure**

| row | why |
|---|---|
| **A-0067-AUDIT** | decided by Francesco 2026-10-06 (R0523's Q2): the open-record read passes on one core; R0527's R15 and X2–X4/X6 record it; residual C-0067-CORES is already *Components on Cores*'. Closed in the register 2026-10-06 (R0527) |
| **A-0067-BACKEDGE** | Denise's part closed at R0526's freeze (ratified form A1.D4, R13), Paula's at R0527's (A1, R15); the cores' proof is *Components on Cores*'. Closed in the register 2026-10-06 |
| **R-IC-QUIET** | resolved at R0525's Gate 3 (S8.2), closed at its freeze (register: CLOSED 2026-10-04) |
| **C-0068-RPO** | classified at R0525 (A2.D8, named exception E-RPO†), closed at its freeze; reopening trigger carried in the note: the R-PO† runners gain a line watch, or those images' disk use changes (register: CLOSED 2026-10-04) |
| **R-0069-M2** | fixed in both exporters at R0525's Gate 3 and folded in with Francesco's approval (A2 Decision 4); its remainders are R-0070-SWAP and R-SW-EXP† (register: CLOSED 2026-10-04) |
| **R-SW-INSERT-STOP†** (ADR-0071) | the reading the row waited for: `insert_us=3878` at R0529's sitting, against the 19,967 µs trigger (not fired); R0529's sitting register did not list it, this audit does |
| **R-SW-WORKBENCH†** (ADR-0071) | observed at R0529's sitting: the Shell window flashes and a diskette icon appears; both round trips completed and `dir df0:` showed `Cbis`, so no requester blocked steps 4–5 |

*Closed already, no action:* R-IC-OBS (2026-10-04, R0524), R-0524-BOARD
(2026-10-04, R0525's sitting), R-IC-SWAPTIME and R-IC-DISKPC (2026-10-05,
R0529). *Opened and closed inside a release, never entered here:* R-DN-RING†
(R0526), R-X2-TAIL† and R-X6-CTRL† (R0527 revision 2). R-WB1 is closed on the
host (R0530); its board half is group E, its original finding group F.

**B — already owned by a later milestone, the Roadmap or a named release; no action (20)**

R-IC-PORTCORE (*Components on Cores*, new ADR that changes an observation);
R-PA1 (owner moved to *Components on Cores* at R0527's freeze; the register's row
now names it); R-IC-SERIAL (the
release that builds a serial far end); R-SK7-CORES, R-DN4, C-0067-CORES,
R-DN6 (*Components on Cores*; R-DN6 still unattributed, the `r0472-ref`
sitting attributes it, and R0528's sitting measures its cost); R-DN5 (the
Roadmap revision that admits NTSC). Registered elsewhere: R-IC-DISKCORE†,
R-IC-DISKSTOP† (ADR-0068 A2, *Components on Cores*); E-PROF† (R0526);
R-PA6† (R0527); R-PRES-INSTR-CORES†, R-PRES-FULL† (with its named exception
E-PRES-FULL†), R-PRES-CORES†, R-PRES-DEFER†, R-IP1†, C-IP2†, C-PRES-MIX†
(ADR-0072, *Components on Cores*); R-0023-PREV† (ADR-0023 A1: the next release
that changes the barrier hash's field list).

**C — owned by the milestone, successor already named in ratified text: move to *Components on Cores* (2)**

| row | where the successor is named |
|---|---|
| **R-IC-ORACLE** | ADR-0072's register: presentation's part decided "not hashed", trigger *Components on Cores*' Gate 0; Denise's (R0526 Q1) and Paula's (R0527: trigger a board/host audio divergence) parts decided "not folded"; input and disk blindness recorded with stand-ins (R0524, R0525). Moves as a standing decision to be re-read when the components leave the bus core |
| **O-AUDIO-DMA** | R0527 (Question B, decided: do not expose, register): trigger Paula on another core. The mixed output is compared exactly at ε = 0 in every release |

**D — owned by the milestone, no successor named: proposed (23)**

*To *Components on Cores* (22).* Reason common to the group: the row either
concerns a record, queue, mirror or log that crosses a core there, or is a
board-comparison convention whose evidence that milestone's acceptance ("the
Oracle passes on host and board") first exercises; each trigger is unchanged.

| rows | reason |
|---|---|
| R-DN1, R-0068-FIFO, R-PA3, R-DN-FLAG† (R0526) | chosen capacities and terminal capacity failures of the record, restated with derivations at R0526/R0527; re-derived with R-DN4's queue depth |
| R-0068-TA, C-0068-Q | the input queue's type-ahead and capacity; the port's cores change (R-IC-PORTCORE) comes with the same ADR |
| R-0070-SWAP, R-IC-ADFSIZE†, R-SW-EXP† | swaps in the board comparison and their exporter edges; R-IC-ADFSIZE† and R-SW-EXP† are owned by "R-0070-SWAP's release" and follow it |
| R-0070-MOUSE, R-0070-LOC, R-0070-KV, R-0070-TX, R-IC-DISKBOARD† | board-comparison and board-sitting findings, each with its own evidence trigger (a mouse-driven title, a named field, `[BK]`, UART stalls, `wt_failures>0`); R-IC-DISKBOARD† is never closed by lapse |
| R-SW-POLL†, R-SW-WRITE-EMPTY†, R-SW-INSERT-WRITE†, R-SW-BURST† | the swap's conventions and one unreproduced observation (R0529's sitting: two gestures, two swaps, "not reproduced", kept open by that sitting); hardware-evidence triggers, re-read with R-IC-DISKCORE† |
| R-IC-OBS-X | restated at the closure: open (a) state reached through a call, (d) L2, (e) R3's const pointer, (f) R4d's libc calls, (g) the exporter loader (covered in shape, row (14)), (i) R0526's items and the single-slot cursor, (i)(iv) the log's slot, (v) memory ordering across cores; **closed**: (b) (R0526 R12, R0527), (c) for Denise (R13) and Paula (R15), (h) by R0528's R18 once it freezes (group E). What remains is what a core boundary exposes |
| C-0069-FLD | Form H (ADR-0072 Q7): the row stands as ADR-0069 recorded it; presentation's release R0528 leaves no owner; the board's field skip is re-decided where presentation is placed on a core (R0510-B waits there) |
| C-PRES-ERR† | a driver that continues after a step error (both halt today) |
| E-IC-CITE | its trigger is the next edit of the rows that cite the drifted lines; *Components on Cores* amends ADR-0066/0067/0068 and sweeps them. Newly drifted: ADR-0072's `:140` for R0510 is now `:141`, and R0527's `0067:533-535` → `537-539` |

*To *SMP Substrate* (1).* **R-TEST-WS**: `write_sectors` fails intermittently
under `ctest -j4` on the shared card-image directory; SMP Substrate's every step
"passes the Reference build's host verification", which is where the flake costs.
Trigger unchanged; the fix gives each test its own directory.

**E — closed by the pending sitting or by R0528's freeze (8)**

| row | closed by |
|---|---|
| **R-WB1-BOARD** | the sitting's Part 1 (`r0530-bench`): Workbench reaches the desktop after `makedir A`, `makedir B`, power cycle, `dir df0:` shows A and B; a hang reopens R-WB1 |
| **A-0068-AUDIT** | R0528's freeze: input (R0524), disk (R0525), the drain passes, presentation detached, instruments classified (ADR-0072 D9, Q2 admitted) |
| **R-0069-STAMP** | R0528's freeze: T-STAMP reproduces the Reference at ε = 0 on the RESET-loop ROMs (Gate 3) |
| **R-PA5** | R0528's freeze, for machines with a log (the sink contract refuses a reset from a callback); the remainder (the in-clock schedule) moves to *Components on Cores*, trigger unchanged |
| **E-STATUS-GEN†, E-REFUSED†** | R0528's freeze: they become members of ADR-0072 D9's class (I) and cease to be named exceptions of the check |
| **C-PRES-PICT†** | R0528's freeze records Francesco's decision (Q7, Form H: HEAD's picture); a later change is a release of its own |
| **R-PRES-COPY†** | R0528's Gate 4 reads the sitting's `ratio` against the `r0530-bench` control and the freeze records the figure; trigger for the remedy release: `ratio` one point or more below the control at the same title and `t=` |

R0528's own **board acceptance** (the picture and audio the same as the control,
by Francesco's look and listen over 90 seconds per part) is the sitting's Part 2.

**F — carried, Francesco's (8)**

R0510 (presentation at vblank; R0510-B parked until *Components on Cores* by his
decision of 2026-10-02; a GIC source ruling would be the other way to a timer
interrupt); R-PT8 (a board finding, his sittings); R-WB1 (his original finding
as the Reference's file words it is "the busy pointer stays up after
write-then-read", this file's as the reboot hang closed on the host by R0530;
whether they are one is his to say); R-BL-IDLE and the Reference's residual
register (held in `FROZEN_REFERENCE_MILESTONE_STATE.md` and
`PLATFORM_INPUT_MILESTONE_STATE.md`); R-0023-I5† and R-0023-TIMING† (ADR-0023
A1: the level latch and its same-colour-clock timing are interpretations; owner
Francesco, trigger an original A500 or an admitted source); C-SW1† (the swap's
100-field interval; trigger his recollection of a real swap); R-SW-LOSS† (a
write in flight at the eject is lost; trigger a sitting that judges it
unacceptable). Not the milestone's to close; they pass as carried.

**Inconsistencies found in the register: repaired 2026-10-07.** Seven defects
(the † rows absent from the register; five closed rows still reading OPEN or
DECIDED; R-PA1's stale owner; R-IC-OBS-X's missing item (i) and closures of (b),
(c), (h); three rows with text in the wrong columns; the release ledger out of
order; R-WB1 described differently here and in `FROZEN_REFERENCE_MILESTONE_STATE.md`)
were repaired in this file and in the Reference's file on 2026-10-07: the
† rows are entered under *Rows entered 2026-10-07* in the register, with three
rows of the same ADR registers the audit had not listed (R-0023-SERVERS,
R-0023-REFID, C-PRES-2WRAP). The audit's proposals above (groups A–F) remain
proposals for Francesco's closure decision.
